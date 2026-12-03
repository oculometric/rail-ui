#include "context.hpp"
#include "graphics.hpp"
#include "metrics.hpp"

#define GLFW_INCLUDE_NONE
#if RGK_VULKAN_BACKEND
#define GLFW_INCLUDE_VULKAN
#endif
#include <GLFW/glfw3.h>
#if RGK_VULKAN_BACKEND
#include <vulkan/vulkan.h>
#else
#include <glad.h>
#endif
#include <unordered_map>

using namespace rgk;

#if !_WIN32
[[clang::no_destroy]]
#endif
static std::unordered_map<GLFWwindow*, Context_t*> windows;

void Context_t::setTitle(const std::string& new_title) { glfwSetWindowTitle(window, new_title.c_str()); }

void Context_t::setIcon(const uint8_t* data, uint32_t width, uint32_t height)
{
    if (data != nullptr)
    {
        GLFWimage image{ static_cast<int>(width), static_cast<int>(height), const_cast<uint8_t*>(data) };
        glfwSetWindowIcon(window, 1, &image);
    }
}

void Context_t::setSize(IVec2 new_size) { glfwSetWindowSize(window, new_size.x, new_size.y); }

void Context_t::setBorderless(bool borderless) { glfwSetWindowAttrib(window, GLFW_DECORATED, !borderless); }

void Context_t::setResizable(bool resizable) { glfwSetWindowAttrib(window, GLFW_RESIZABLE, resizable); }

void Context_t::setAspectRatioLock(int width, int height)
{ glfwSetWindowAspectRatio(window, width, height); }

void Context_t::clearAspectRatioLock() { glfwSetWindowAspectRatio(window, GLFW_DONT_CARE, GLFW_DONT_CARE); }

void Context_t::setCursor(CursorShape type)
{
    if (type < CURSOR_DONT_CARE) glfwSetCursor(window, cursors[type]);
}

void Context_t::writeClipboard(const std::string& value) { glfwSetClipboardString(nullptr, value.c_str()); }

std::string Context_t::readClipboard()
{
    const char* str = glfwGetClipboardString(nullptr);
    if (str) return str;
    return "";
}

void Context_t::initWindow()
{
    if (windows.empty())
    {
        // init GLFW
#if !_WIN32
#if RGK_GRAPHICS_DEBUG
        glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11);
#endif
#endif
        glfwInit();
    }

    {
// create window
#if RGK_VULKAN_BACKEND
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
#else
        glfwWindowHint(GLFW_CLIENT_API, GLFW_OPENGL_API);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#endif
        glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
        if (has_transparent_framebuffer)
        {
#if !RGK_GRAPHICS_DEBUG
            glfwWindowHint(GLFW_TRANSPARENT_FRAMEBUFFER, GLFW_TRUE);
#else
            RGK_NEVER(true, "transparent framebuffer not supported")
#endif
        }
        glfwWindowHint(GLFW_SAMPLES, 4);
        window = glfwCreateWindow(1024, 1024, "unknown RGK context", nullptr,
            parent_context.lock() ? parent_context.lock()->window : nullptr);
        glfwFocusWindow(window);
        glfwShowWindow(window);
#if !RGK_VULKAN_BACKEND
        glfwMakeContextCurrent(window);
        glfwSwapInterval(0);
#endif

        // get size
        glfwGetFramebufferSize(window, &window_size.x, &window_size.y);

        // configure window input
        glfwSetInputMode(window, GLFW_LOCK_KEY_MODS, GLFW_TRUE);
        glfwSetKeyCallback(window, keyFunction);
        glfwSetCharCallback(window, charFunction);
        glfwSetMouseButtonCallback(window, mouseFunction);
        glfwSetScrollCallback(window, scrollFunction);

        // insert into the window map for input redirection
        windows[window] = this;
    }

    {
        // load cursors
        cursors[CURSOR_NORMAL]            = nullptr;
        cursors[CURSOR_RESIZE_HORIZONTAL] = glfwCreateStandardCursor(GLFW_RESIZE_EW_CURSOR);
        cursors[CURSOR_RESIZE_VERTICAL]   = glfwCreateStandardCursor(GLFW_RESIZE_NS_CURSOR);
        cursors[CURSOR_RESIZE_TLBR]       = glfwCreateStandardCursor(GLFW_RESIZE_NWSE_CURSOR);
        cursors[CURSOR_RESIZE_BLTR]       = glfwCreateStandardCursor(GLFW_RESIZE_NESW_CURSOR);
        cursors[CURSOR_TEXT]              = glfwCreateStandardCursor(GLFW_IBEAM_CURSOR);
        cursors[CURSOR_CROSSHAIR]         = glfwCreateStandardCursor(GLFW_CROSSHAIR_CURSOR);
        cursors[CURSOR_HAND]              = glfwCreateStandardCursor(GLFW_POINTING_HAND_CURSOR);
        cursors[CURSOR_BUSY]              = glfwCreateStandardCursor(GLFW_NOT_ALLOWED_CURSOR);
    }
}

#if RGK_VULKAN_BACKEND
#define CHECK_RESULT(call, args)                                                               \
    {                                                                                          \
        VkResult _result = call args;                                                          \
        if (_result != VK_SUCCESS)                                                             \
        {                                                                                      \
            RGK_NEVER(true, #call " failed with error " + vk::to_string((vk::Result)_result)); \
        }                                                                                      \
    }

static VkInstance vk_instance  = VK_NULL_HANDLE;
static VkSurfaceKHR vk_surface = VK_NULL_HANDLE;
#endif

void Context_t::initGraphicsAPI()
{
#if RGK_VULKAN_BACKEND
    if (!vk_instance)
    {
        // application info
        VkApplicationInfo app_info{};
        app_info.sType              = VK_STRUCTURE_TYPE_APPLICATION_INFO;
        app_info.pApplicationName   = "unknown";
        app_info.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
        app_info.pEngineName        = "rgk";
        app_info.engineVersion      = VK_MAKE_VERSION(1, 0, 0);
        app_info.apiVersion         = VK_API_VERSION_1_4;

        // use extensions required by GLFW
        VkInstanceCreateInfo create_info{};
        create_info.sType            = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        create_info.pApplicationInfo = &app_info;

        // query which instance extensions are needed by GLFW
        uint32_t glfw_extension_count;
        const char** glfw_extensions = glfwGetRequiredInstanceExtensions(&glfw_extension_count);
        std::vector<const char*> extensions_to_enable(glfw_extension_count);
        memcpy(extensions_to_enable.data(), glfw_extensions,
            extensions_to_enable.size() * sizeof(const char*));
        create_info.enabledExtensionCount   = static_cast<uint32_t>(extensions_to_enable.size());
        create_info.ppEnabledExtensionNames = extensions_to_enable.data();

        std::vector<std::string> desired_instance_layers;
        uint32_t instance_layer_count;
        CHECK_RESULT(vkEnumerateInstanceLayerProperties, (&instance_layer_count, nullptr));
        std::vector<VkLayerProperties> available_instance_layers(instance_layer_count);
        vkEnumerateInstanceLayerProperties(&instance_layer_count, available_instance_layers.data());
        // check if all the required instance layers exist
        std::vector<const char*> enabled_instance_layers;
        for (const VkLayerProperties& layer : available_instance_layers)
        {
            auto it =
                std::find(desired_instance_layers.begin(), desired_instance_layers.end(), layer.layerName);
            if (it == desired_instance_layers.end()) continue;
            enabled_instance_layers.push_back(layer.layerName);
            desired_instance_layers.erase(it);
        }
        for (const std::string& layer : desired_instance_layers)
            RGK_NEVER(true, "instance layer not found: " + layer);
        // enable whichever layers were selected, if available
        create_info.enabledLayerCount   = static_cast<uint32_t>(enabled_instance_layers.size());
        create_info.ppEnabledLayerNames = enabled_instance_layers.data();

        // create the vulkan instance
        CHECK_RESULT(vkCreateInstance, (&create_info, nullptr, &vk_instance));

        // create window surface
        CHECK_RESULT(glfwCreateWindowSurface, (vk_instance, window, nullptr, &vk_surface));

        // TODO: pick physical device (the first one)
        // TODO: pull out queue families, create queues
        // TODO: create logical device
        // TODO: create descriptor pool

        // TODO: initialise the vulkan API here!
        RGK_NEVER(true, "unimplemented function");
    }
#else
    // initialise OpenGL
    glfwMakeContextCurrent(window);
#if !_WIN32
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wcast-function-type-strict"
#endif
    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)))
        RGK_NEVER(true, "failed to initialize GLAD")
#if !_WIN32
#pragma clang diagnostic pop
#endif
#endif
}

void Context_t::destroyWindow()
{
    if (window)
    {
        glfwDestroyWindow(window);

        windows.erase(window);
    }
    glfwPollEvents();
    if (windows.empty())
    {
#if RGK_VULKAN_BACKEND
        // TODO: shut down vulkan!
#endif
        glfwTerminate();
    }
}

bool Context_t::doWindowEvents()
{
    glfwPollEvents();

    bool has_modal_child = false;
    for (auto it = child_contexts.begin(); it != child_contexts.end();)
    {
        auto child = *it;
        has_modal_child |= child->doWindowEvents();
        if (child->window_should_close)
        {
            child->graphics_module.reset();
            glfwDestroyWindow(child->window);
            windows.erase(child->window);
            child->window = nullptr;
            it            = child_contexts.erase(it);
            continue;
        }
        if (!child->window_is_minimised) child->doInput();
        child->doAudio();
        if (!child->window_is_minimised) child->doGraphics();
        ++it;
    }

    if ((glfwWindowShouldClose(window) || window_should_close) && !has_modal_child)
        window_should_close = true;
    glfwSetWindowShouldClose(window, window_should_close);

    glfwGetFramebufferSize(window, &window_size.x, &window_size.y);

    return has_modal_child | is_modal;
}

void Context_t::doInput()
{
    metrics_manager->timer(METRIC_TIME_INPUT_PROCESSING, false);

    double x, y;
    glfwGetCursorPos(window, &x, &y);
    input_module->update(FVec2{ static_cast<float>(x), static_cast<float>(y) });

    metrics_manager->timer(METRIC_TIME_INPUT_PROCESSING, true);
}

void Context_t::doAudio()
{
    metrics_manager->timer(METRIC_TIME_AUDIO_PROCESSING, false);

    // TODO: audio

    metrics_manager->timer(METRIC_TIME_AUDIO_PROCESSING, true);
}

void Context_t::doGraphics()
{
    metrics_manager->timer(METRIC_TIME_GRAPHICS_PROCESSING, false);

#if !RGK_VULKAN_BACKEND
    glfwMakeContextCurrent(window);
#endif
    graphics_module->render();

    metrics_manager->timer(METRIC_TIME_GRAPHICS_PROCESSING, true);
    glfwSwapBuffers(window);
}

void Context_t::keyFunction(GLFWwindow* window, int key, int scancode, int action, int mods) noexcept
{
    InputModifier modifiers = MODIFIER_NONE;
    if (mods & GLFW_MOD_ALT) modifiers = modifiers | MODIFIER_ALT;
    if (mods & GLFW_MOD_CAPS_LOCK) modifiers = modifiers | MODIFIER_CAPS;
    if (mods & GLFW_MOD_CONTROL) modifiers = modifiers | MODIFIER_CTRL;
    if (mods & GLFW_MOD_NUM_LOCK) modifiers = modifiers | MODIFIER_NUM;
    if (mods & GLFW_MOD_SHIFT) modifiers = modifiers | MODIFIER_SHIFT;
    if (mods & GLFW_MOD_SUPER) modifiers = modifiers | MODIFIER_SUPER;
    if (action == GLFW_PRESS) modifiers = modifiers | MODIFIER_PRESSED;
    if (action == GLFW_REPEAT) modifiers = modifiers | MODIFIER_HELD;

    InputEvent event = { { key }, modifiers, false, static_cast<uint64_t>(time(nullptr)) };
    windows[window]->input_module->submitEvent(event);
}

void Context_t::charFunction(GLFWwindow* window, unsigned int codepoint) noexcept
{
    InputEvent event = { { codepoint }, MODIFIER_PRESSED, true, static_cast<uint64_t>(time(nullptr)) };
    windows[window]->input_module->submitEvent(event);
}

void Context_t::mouseFunction(GLFWwindow* window, int button, int action, int mods) noexcept
{
    InputModifier modifiers = MODIFIER_NONE;
    if (mods & GLFW_MOD_ALT) modifiers = modifiers | MODIFIER_ALT;
    if (mods & GLFW_MOD_CAPS_LOCK) modifiers = modifiers | MODIFIER_CAPS;
    if (mods & GLFW_MOD_CONTROL) modifiers = modifiers | MODIFIER_CTRL;
    if (mods & GLFW_MOD_NUM_LOCK) modifiers = modifiers | MODIFIER_NUM;
    if (mods & GLFW_MOD_SHIFT) modifiers = modifiers | MODIFIER_SHIFT;
    if (mods & GLFW_MOD_SUPER) modifiers = modifiers | MODIFIER_SUPER;
    if (action == GLFW_PRESS) modifiers = modifiers | MODIFIER_PRESSED;
    if (action == GLFW_REPEAT) modifiers = modifiers | MODIFIER_HELD;
    InputButton but;
    switch (button)
    {
    case GLFW_MOUSE_BUTTON_LEFT:   but = MOUSE_LEFT; break;
    case GLFW_MOUSE_BUTTON_RIGHT:  but = MOUSE_RIGHT; break;
    case GLFW_MOUSE_BUTTON_MIDDLE: but = MOUSE_MIDDLE; break;
    case GLFW_MOUSE_BUTTON_4:      but = MOUSE_4; break;
    case GLFW_MOUSE_BUTTON_5:      but = MOUSE_5; break;
    case GLFW_MOUSE_BUTTON_6:      but = MOUSE_6; break;
    case GLFW_MOUSE_BUTTON_7:      but = MOUSE_7; break;
    case GLFW_MOUSE_BUTTON_8:      but = MOUSE_8; break;
    default:                       break;
    }

    InputEvent event = { but, modifiers, false, static_cast<uint64_t>(time(nullptr)) };
    windows[window]->input_module->submitEvent(event);
}

void Context_t::scrollFunction(GLFWwindow* window, double xoffset, double yoffset) noexcept
{
    windows[window]->input_module->submitScroll(
        FVec2{ static_cast<float>(xoffset), static_cast<float>(yoffset) });
}
