#include "context.hpp"

#include "graphics.hpp"
#include "input.hpp"
#include "metrics.hpp"

#include <unordered_map>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <chrono>
#include <glad.h>
#include <stdexcept>
#include <thread>

using namespace rgk;

static std::unordered_map<GLFWwindow*, Context_t*> windows;

Context Context_t::create(bool transparent_framebuffer)
{
    Context context          = std::shared_ptr<Context_t>(new Context_t(transparent_framebuffer));
    context->weak_self       = context;
    context->graphics_module = Graphics_t::create(context);
    context->input_module    = Input_t::create(context);
    context->metrics_manager = Metrics_t::create();
    context->root_widget     = context->createWidget<Widget>();
    // TODO: init audio
    return context;
}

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

void Context_t::setCursor(Cursor type) { glfwSetCursor(window, cursors[type]); }

void Context_t::setRefreshRateLimit(float milliseconds) { refresh_rate_limit = milliseconds; }

IVec2 Context_t::getSize() const { return window_size; }

bool Context_t::isMinimised() const { return window_is_minimised; }

bool Context_t::hasTransparentFramebuffer() const { return has_transparent_framebuffer; }

bool Context_t::isClosing() const { return window_should_close; }

void Context_t::writeClipboard(const std::string& value) { glfwSetClipboardString(nullptr, value.c_str()); }

std::string Context_t::readClipboard()
{
    const char* str = glfwGetClipboardString(nullptr);
    if (str) return str;
    return "";
}

void Context_t::update()
{
    if (parent_context.lock()) return;

    metrics_manager->timer(METRIC_TIME_INPUT_TO_SCREEN, false);
    doWindowEvents();
    if (!window_is_minimised) doInput();
    doWidgetUpdate();
    doAudio();
    if (!window_is_minimised) doGraphics();
    metrics_manager->timer(METRIC_TIME_INPUT_TO_SCREEN, true);
    metrics_manager->tickFrame();

    float active_duration = metrics_manager->queryTimerMetric(METRIC_TIME_INPUT_TO_SCREEN);
    float underflow       = refresh_rate_limit - active_duration;
    if (underflow > 0.0f) std::this_thread::sleep_for(std::chrono::duration<float, std::milli>(underflow));
}

void Context_t::requestClose() { window_should_close = true; }

void Context_t::rejectClose() { window_should_close = false; }

Graphics Context_t::getGraphics() const { return graphics_module; }

Input Context_t::getInput() const { return input_module; }

Metrics rgk::Context_t::getMetrics() const { return metrics_manager; }

Context Context_t::spawnChild(bool modal)
{
    Context context          = std::shared_ptr<Context_t>(new Context_t(false, weak_self));
    context->weak_self       = context;
    context->is_modal        = modal;
    context->graphics_module = Graphics_t::create(context);
    context->input_module    = Input_t::create(context);
    context->metrics_manager = Metrics_t::create();
    context->root_widget     = context->createWidget<Widget>();

    // TODO: init audio

    child_contexts.push_back(context);
    return context;
}

Context_t::Context_t(bool transparent_framebuffer, std::weak_ptr<Context_t> parent)
{
    parent_context = parent;
    if (windows.empty())
    {
        // init GLFW
#if defined(_WIN32)
#else
#if defined(RGK_GRAPHICS_DEBUG)
        glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11);
#endif
#endif
        glfwInit();
    }

    {
        // create window
        glfwWindowHint(GLFW_CLIENT_API, GLFW_OPENGL_API);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
        if (transparent_framebuffer)
        {
#if !defined(RGK_GRAPHICS_DEBUG)
            has_transparent_framebuffer = true;
            glfwWindowHint(GLFW_TRANSPARENT_FRAMEBUFFER, GLFW_TRUE);
#else
            throw std::runtime_error("transparent framebuffer not supported.");
#endif
        }
        glfwWindowHint(GLFW_SAMPLES, 4);
        window = glfwCreateWindow(1024, 1024, "unknown RGK context", nullptr,
            parent_context.lock() ? parent_context.lock()->window : nullptr);
        glfwFocusWindow(window);
        glfwShowWindow(window);
        glfwMakeContextCurrent(window);
        glfwSwapInterval(0);

        // get size
        glfwGetFramebufferSize(window, &window_size.x, &window_size.y);

        // configure window input
        glfwSetInputMode(window, GLFW_LOCK_KEY_MODS, GLFW_TRUE);
        glfwSetKeyCallback(window, keyFunction);
        glfwSetCharCallback(window, charFunction);
        glfwSetMouseButtonCallback(window, mouseFunction);
        glfwSetScrollCallback(window, scrollFunction);

        // glfwSetFramebufferSizeCallback()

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

    {
        // initialise OpenGL
        glfwMakeContextCurrent(window);
        if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
            throw std::runtime_error("failed to initialize GLAD");
    }
}

Context_t::~Context_t()
{
    if (window)
    {
        root_widget.reset();
        graphics_module.reset();
        input_module.reset();
        metrics_manager.reset();

        glfwDestroyWindow(window);

        windows.erase(window);
    }
    glfwPollEvents();
    if (windows.empty()) glfwTerminate();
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
    input_module->update(FVec2(x, y));

    metrics_manager->timer(METRIC_TIME_INPUT_PROCESSING, true);
}

void Context_t::doWidgetUpdate()
{
    metrics_manager->timer(METRIC_TIME_HEIRARCHY_PROCESSING, false);

    // make sure every widget actually has a parent, except the root
    for (auto widget : allocated_widgets)
    {
        if (!widget.lock()->getTransform().getParent())
            widget.lock()->getTransform().setParent(root_widget);
    }

    // find and queue up widgets in order by traversing the entire widget tree
    std::vector<Widget> all_widgets;
    {
        size_t search_start = 0;
        if (root_widget->isEnabled()) all_widgets.push_back(root_widget);
        while (search_start < all_widgets.size())
        {
            const auto& current = all_widgets[search_start]->getTransform();
            for (size_t child_index = 0; child_index < current.countChildren(); ++child_index)
            {
                if (current.getChild(child_index)->isEnabled())
                    all_widgets.push_back(current.getChild(child_index));
            }
            ++search_start;
        }
    }

    // ensure root widget transform state, in case someone fucked with it (parent, mode, position, size)
    root_widget->getTransform().setParent(nullptr);
    root_widget->getTransform().setPosition(pixels(0, 0));
    root_widget->getTransform().setSize(pixels(getSize()));
    root_widget->getTransform().setAnchor(ANCHOR_TOP_LEFT);
    root_widget->getTransform().setPivot(ANCHOR_TOP_LEFT);

    // TODO: do input, focus processing

    // TODO: do redrawing (maybe)

    for (auto& widget : all_widgets) widget->doUpdate();

    metrics_manager->timer(METRIC_TIME_HEIRARCHY_PROCESSING, true);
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

    glfwMakeContextCurrent(window);
    graphics_module->render();

    metrics_manager->timer(METRIC_TIME_GRAPHICS_PROCESSING, true);
    glfwSwapBuffers(window);
}

void Context_t::keyFunction(GLFWwindow* window, int key, int scancode, int action, int mods)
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

    InputEvent event = { static_cast<InputButton>(key), modifiers, false,
        static_cast<uint64_t>(time(nullptr)) };
    windows[window]->input_module->submitEvent(event);
}

void Context_t::charFunction(GLFWwindow* window, unsigned int codepoint)
{
    InputEvent event = { static_cast<InputButton>(codepoint), MODIFIER_PRESSED, true,
        static_cast<uint64_t>(time(nullptr)) };
    windows[window]->input_module->submitEvent(event);
}

void Context_t::mouseFunction(GLFWwindow* window, int button, int action, int mods)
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
    }

    InputEvent event = { but, modifiers, false, static_cast<uint64_t>(time(nullptr)) };
    windows[window]->input_module->submitEvent(event);
}

void Context_t::scrollFunction(GLFWwindow* window, double xoffset, double yoffset)
{ windows[window]->input_module->submitScroll(FVec2(xoffset, yoffset)); }
