#include "audio.hpp"
#include "context.hpp"
#include "graphics.hpp"
#include "input.hpp"
#include "metrics.hpp"

#define GLFW_INCLUDE_NONE
#if RAIL_VULKAN_BACKEND && RAIL_ENABLE_GRAPHICS
#define GLFW_INCLUDE_VULKAN
#endif
#include <GLFW/glfw3.h>
#if RAIL_ENABLE_GRAPHICS
#if RAIL_VULKAN_BACKEND
#include "../graphics/vulkan_helper.hpp"
#else
#include <glad.h>
#endif
#endif
#include <cstring>
#include <unordered_map>
#define GLFW_CHECK                                                           \
    {                                                                        \
        const char* _temp = nullptr;                                         \
        while (glfwGetError(&_temp) != GLFW_NO_ERROR) printf("%s\n", _temp); \
    }
#include <thread>

using namespace rail;

#if !_WIN32
[[clang::no_destroy]]
#endif
static std::unordered_map<GLFWwindow*, Context_t*> windows;

#if RAIL_VULKAN_BACKEND && RAIL_ENABLE_GRAPHICS
static VkInstance vk_instance              = VK_NULL_HANDLE;
static VkPhysicalDevice vk_physical_device = VK_NULL_HANDLE;
static uint32_t vk_graphics_queue_family   = 0;
static uint32_t vk_present_queue_family    = 0;
static VkDevice vk_device                  = VK_NULL_HANDLE;
static VkQueue vk_graphics_queue           = VK_NULL_HANDLE;
static VkQueue vk_present_queue            = VK_NULL_HANDLE;

VkInstance& rail::getInstance() { return vk_instance; }
VkPhysicalDevice& rail::getPhysicalDevice() { return vk_physical_device; }
uint32_t& rail::getGraphicsQueueFamily() { return vk_graphics_queue_family; }
uint32_t& rail::getPresentQueueFamily() { return vk_present_queue_family; }
VkDevice& rail::getDevice() { return vk_device; }
VkQueue& rail::getGraphicsQueue() { return vk_graphics_queue; }
VkQueue& rail::getPresentQueue() { return vk_present_queue; }

#if RAIL_GRAPHICS_DEBUG
static VkDebugUtilsMessengerEXT vk_debug_messenger = VK_NULL_HANDLE;

static VKAPI_ATTR VkBool32 VKAPI_CALL vulkanDebugCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT message_severity, VkDebugUtilsMessageTypeFlagsEXT message_type,
    const VkDebugUtilsMessengerCallbackDataEXT* callback_data, void* user_data)
{
    switch (message_severity)
    {
    case VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT:
        printf("compliance (verbose): %s\n", callback_data->pMessage);
        break;
    case VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT:
        printf("compliance    (info): %s\n", callback_data->pMessage);
        break;
    case VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT:
        printf("compliance (warning): %s\n", callback_data->pMessage);
        break;
    case VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT:
        printf("compliance   (error): %s\n", callback_data->pMessage);
        break;
    default: break;
    }

    return VK_FALSE;
}
#endif
#endif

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

void Context_t::setResizable(bool resizable)
{
    glfwSetWindowAttrib(window, GLFW_RESIZABLE, resizable);
    is_resizable = resizable;
}

void Context_t::setAspectRatioLock(int width, int height)
{ glfwSetWindowAspectRatio(window, width, height); }

void Context_t::clearAspectRatioLock() { glfwSetWindowAspectRatio(window, GLFW_DONT_CARE, GLFW_DONT_CARE); }

void Context_t::setCursor(CCursor type)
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
#if RAIL_GRAPHICS_DEBUG
        glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11);
#endif
#endif
        if (glfwInit() != GLFW_TRUE)
        {
            GLFW_CHECK
            RAIL_NEVER(true, "GLFW init failed")
        }
    }

    {
        // create window
#if RAIL_ENABLE_GRAPHICS
#if RAIL_VULKAN_BACKEND
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
#else
        glfwWindowHint(GLFW_CLIENT_API, GLFW_OPENGL_API);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
//        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#endif
#else
        glfwWindowHint(GLFW_CLIENT_API, GLFW_OPENGL_API);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 1);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
#endif
        glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
        if (has_transparent_framebuffer)
        {
#if !RAIL_GRAPHICS_DEBUG
            glfwWindowHint(GLFW_TRANSPARENT_FRAMEBUFFER, GLFW_TRUE);
#else
            RAIL_NEVER(true, "transparent framebuffer not supported")
#endif
        }
        glfwWindowHint(GLFW_SAMPLES, 4);
        window = glfwCreateWindow(1024, 1024, "unknown RAIL context", nullptr,
            parent_context.lock() ? parent_context.lock()->window : nullptr);
        GLFW_CHECK
        RAIL_NEVER(window == nullptr, "unable to initialise GLFW window")
        glfwFocusWindow(window);
        glfwShowWindow(window);
#if !(RAIL_VULKAN_BACKEND && RAIL_ENABLE_GRAPHICS)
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
        glfwSetFramebufferSizeCallback(window,
            [](GLFWwindow* w, int width, int height) { windows[w]->window_size = { width, height }; });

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

void Context_t::initGraphicsAPI()
{
#if RAIL_ENABLE_GRAPHICS
#if RAIL_VULKAN_BACKEND
    if (!vk_instance)
    {
        // application info
        VkApplicationInfo app_info{};
        app_info.sType              = VK_STRUCTURE_TYPE_APPLICATION_INFO;
        app_info.pApplicationName   = "unknown";
        app_info.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
        app_info.pEngineName        = "rail";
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
#if RAIL_GRAPHICS_DEBUG
        extensions_to_enable.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
#endif
        create_info.enabledExtensionCount   = static_cast<uint32_t>(extensions_to_enable.size());
        create_info.ppEnabledExtensionNames = extensions_to_enable.data();

        std::vector<std::string> desired_instance_layers = {
#if RAIL_GRAPHICS_DEBUG
            "VK_LAYER_KHRONOS_validation"
#endif
        };
        uint32_t instance_layer_count;
        CHECK_RESULT(vkEnumerateInstanceLayerProperties, (&instance_layer_count, nullptr))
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
        for (const std::string& _ : desired_instance_layers)
            RAIL_NEVER(true, "required svulkan instance layer not found")
        // enable whichever layers were selected, if available
        create_info.enabledLayerCount   = static_cast<uint32_t>(enabled_instance_layers.size());
        create_info.ppEnabledLayerNames = enabled_instance_layers.data();

        // create the vulkan instance
        CHECK_RESULT(vkCreateInstance, (&create_info, nullptr, &vk_instance))
#if RAIL_GRAPHICS_DEBUG
        VkDebugUtilsMessengerCreateInfoEXT debug_create_info{};
        debug_create_info.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
        debug_create_info.messageSeverity =
            VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT |
            VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        debug_create_info.messageType             = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                                                    VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                                                    VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
        debug_create_info.pfnUserCallback         = vulkanDebugCallback;
        const auto vkCreateDebugUtilsMessengerExt = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(vk_instance, "vkCreateDebugUtilsMessengerEXT"));
        if (!vkCreateDebugUtilsMessengerExt)
        {
            RAIL_NEVER(true, "debug utils extension not found! debug messenger cannot be created!")
        }
        else
            CHECK_RESULT(vkCreateDebugUtilsMessengerExt,
                (vk_instance, &debug_create_info, nullptr, &vk_debug_messenger))
#endif

        // create window surface
        CHECK_RESULT(glfwCreateWindowSurface,
            (vk_instance, window, nullptr, reinterpret_cast<VkSurfaceKHR*>(&vk_surface)))

        // pick physical device
        uint32_t physical_device_count = 0;
        CHECK_RESULT(vkEnumeratePhysicalDevices, (vk_instance, &physical_device_count, nullptr))
        RAIL_NEVER(physical_device_count == 0, "no devices available for rendering through Vulkan")
        std::vector<VkPhysicalDevice> physical_devices(physical_device_count);
        vkEnumeratePhysicalDevices(vk_instance, &physical_device_count, physical_devices.data());
        vk_physical_device = physical_devices[0];

        // get queues
        uint32_t queue_family_count = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(vk_physical_device, &queue_family_count, nullptr);
        std::vector<VkQueueFamilyProperties> queue_families(queue_family_count);
        vkGetPhysicalDeviceQueueFamilyProperties(vk_physical_device, &queue_family_count,
            queue_families.data());
        uint32_t i = 0;
        for (const auto& queueFamily : queue_families)
        {
            if (queueFamily.queueFlags & VK_QUEUE_GRAPHICS_BIT) vk_graphics_queue_family = i;
            VkBool32 queue_has_present_support = false;
            vkGetPhysicalDeviceSurfaceSupportKHR(vk_physical_device, i,
                static_cast<VkSurfaceKHR>(vk_surface), &queue_has_present_support);
            if (queue_has_present_support) vk_present_queue_family = i;
            ++i;
        }
        std::vector<VkDeviceQueueCreateInfo> queue_create_infos;
        VkDeviceQueueCreateInfo queue_create_info{};
        queue_create_info.sType            = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queue_create_info.queueFamilyIndex = vk_graphics_queue_family;
        queue_create_info.queueCount       = 1;
        const float queue_priority         = 1.0f;
        queue_create_info.pQueuePriorities = &queue_priority;
        queue_create_infos.push_back(queue_create_info);
        if (vk_graphics_queue_family != vk_present_queue_family)
        {
            queue_create_info.queueFamilyIndex = vk_present_queue_family;
            queue_create_infos.push_back(queue_create_info);
        }

        // actually create the logical device
        VkDeviceCreateInfo device_create_info{};
        device_create_info.sType                = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        device_create_info.pQueueCreateInfos    = queue_create_infos.data();
        device_create_info.queueCreateInfoCount = static_cast<uint32_t>(queue_create_infos.size());
        const VkPhysicalDeviceFeatures features{};
        device_create_info.pEnabledFeatures        = &features;
        static const char* required_extensions     = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
        device_create_info.ppEnabledExtensionNames = &required_extensions;
        device_create_info.enabledExtensionCount   = 1;

        CHECK_RESULT(vkCreateDevice, (vk_physical_device, &device_create_info, nullptr, &vk_device))
        vkGetDeviceQueue(vk_device, vk_graphics_queue_family, 0, &vk_graphics_queue);
        vkGetDeviceQueue(vk_device, vk_present_queue_family, 0, &vk_present_queue);
    }
#else
    // initialise OpenGL
    glfwMakeContextCurrent(window);
#if !_WIN32
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wcast-function-type-strict"
#endif
    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)))
        RAIL_NEVER(true, "failed to initialize GLAD")
#if !_WIN32
#pragma clang diagnostic pop
#endif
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
#if RAIL_VULKAN_BACKEND && RAIL_ENABLE_GRAPHICS
    vkDeviceWaitIdle(vk_device);
    vkDestroySurfaceKHR(vk_instance, static_cast<VkSurfaceKHR>(vk_surface), nullptr);
#endif
    if (windows.empty())
    {
#if RAIL_VULKAN_BACKEND && RAIL_ENABLE_GRAPHICS
        vkDestroyDevice(vk_device, nullptr);
        vkDestroyInstance(vk_instance, nullptr);
        vk_instance = nullptr;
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

    return has_modal_child || is_modal;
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

    audio_module->render();

    metrics_manager->timer(METRIC_TIME_AUDIO_PROCESSING, true);
}

void Context_t::runCallbacks() { glfwPollEvents(); }

void Context_t::doGraphics()
{
    metrics_manager->timer(METRIC_TIME_GRAPHICS_PROCESSING, false);

#if !RAIL_VULKAN_BACKEND
    glfwMakeContextCurrent(window);
#else
#endif
    graphics_module->render();

    metrics_manager->timer(METRIC_TIME_GRAPHICS_PROCESSING, true);
#if !RAIL_VULKAN_BACKEND
    glfwSwapBuffers(window);
#endif
#if !RAIL_ENABLE_GRAPHICS
    glfwSwapBuffers(window);
#endif
}

void Context_t::keyFunction(GLFWwindow* window, int key, int scancode, int action, int mods) noexcept
{
    IModifier modifiers = MODIFIER_NONE;
    if (mods & GLFW_MOD_ALT) modifiers = modifiers | MODIFIER_ALT;
    if (mods & GLFW_MOD_CAPS_LOCK) modifiers = modifiers | MODIFIER_CAPS;
    if (mods & GLFW_MOD_CONTROL) modifiers = modifiers | MODIFIER_CTRL;
    if (mods & GLFW_MOD_NUM_LOCK) modifiers = modifiers | MODIFIER_NUM;
    if (mods & GLFW_MOD_SHIFT) modifiers = modifiers | MODIFIER_SHIFT;
    if (mods & GLFW_MOD_SUPER) modifiers = modifiers | MODIFIER_SUPER;
    if (action == GLFW_PRESS) modifiers = modifiers | MODIFIER_PRESSED;
    if (action == GLFW_REPEAT) modifiers = modifiers | MODIFIER_HELD;

    IEvent event = { { key }, modifiers, false, static_cast<uint64_t>(time(nullptr)) };
    windows[window]->input_module->submitEvent(event);
}

void Context_t::charFunction(GLFWwindow* window, unsigned int codepoint) noexcept
{
    IEvent event = { { codepoint }, MODIFIER_PRESSED, true, static_cast<uint64_t>(time(nullptr)) };
    windows[window]->input_module->submitEvent(event);
}

void Context_t::mouseFunction(GLFWwindow* window, int button, int action, int mods) noexcept
{
    IModifier modifiers = MODIFIER_NONE;
    if (mods & GLFW_MOD_ALT) modifiers = modifiers | MODIFIER_ALT;
    if (mods & GLFW_MOD_CAPS_LOCK) modifiers = modifiers | MODIFIER_CAPS;
    if (mods & GLFW_MOD_CONTROL) modifiers = modifiers | MODIFIER_CTRL;
    if (mods & GLFW_MOD_NUM_LOCK) modifiers = modifiers | MODIFIER_NUM;
    if (mods & GLFW_MOD_SHIFT) modifiers = modifiers | MODIFIER_SHIFT;
    if (mods & GLFW_MOD_SUPER) modifiers = modifiers | MODIFIER_SUPER;
    if (action == GLFW_PRESS) modifiers = modifiers | MODIFIER_PRESSED;
    if (action == GLFW_REPEAT) modifiers = modifiers | MODIFIER_HELD;
    IButton but;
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

    IEvent event = { but, modifiers, false, static_cast<uint64_t>(time(nullptr)) };
    windows[window]->input_module->submitEvent(event);
}

void Context_t::scrollFunction(GLFWwindow* window, double xoffset, double yoffset) noexcept
{
    windows[window]->input_module->submitScroll(
        FVec2{ static_cast<float>(xoffset), static_cast<float>(yoffset) });
}
