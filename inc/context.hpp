#pragma once

#include "input.hpp"
#include "rgk_fwd.hpp"
#include "vector.hpp"
#include "widget.hpp"

#include <array>
#include <chrono>
#include <functional>
#include <string>

struct GLFWwindow;
struct GLFWcursor;

namespace rgk
{

enum CursorShape : uint8_t
{
    CURSOR_NORMAL,            // regular cursor
    CURSOR_RESIZE_HORIZONTAL, // horizontal resize arrows
    CURSOR_RESIZE_VERTICAL,   // vertical resize arrows
    CURSOR_RESIZE_TLBR,
    CURSOR_RESIZE_BLTR,
    CURSOR_TEXT,      // I-beam text cursor
    CURSOR_CROSSHAIR, // plus-shaped crosshair
    CURSOR_HAND,      // grabby hand
    CURSOR_BUSY,      // loading wheel or sand-timer cursor
    CURSOR_MAX_ENUM,  // invalid cursor type used for iterating the enum
    CURSOR_DONT_CARE
};

class Context_t final
{
    friend class Widget_t;

private:
    std::weak_ptr<Context_t> weak_self;
    GLFWwindow* window = nullptr;
    IVec2 window_size  = { 0, 0 };
    std::array<GLFWcursor*, CURSOR_MAX_ENUM> cursors;
    bool has_transparent_framebuffer = false;
    float refresh_rate_limit         = 0.0f;
    std::chrono::high_resolution_clock::time_point last_frame_time;

    bool window_should_close = false;
    bool window_is_minimised = false;
    bool already_running     = false;

    std::weak_ptr<Context_t> parent_context;
    bool is_modal = false;
    std::vector<Context> child_contexts;

    Graphics graphics_module;
    Input input_module;
    // Audio audio_module;
    Metrics metrics_manager;

    Widget root_widget;
    std::vector<std::weak_ptr<Widget_t>> allocated_widgets;
    std::weak_ptr<Widget_t> focused_widget;
    std::weak_ptr<Widget_t> last_under_cursor;
    FVec2 mouse_down_positions[(MOUSE_8 - MOUSE_LEFT) + 1];
    std::weak_ptr<Widget_t> mouse_down_widgets[(MOUSE_8 - MOUSE_LEFT) + 1];

public:
    static Context create(bool transparent_framebuffer);
    Context_t& operator=(const Context_t&) = delete;
    Context_t(const Context_t&)            = delete;
    ~Context_t();

    void setTitle(const std::string& new_title);
    void setIcon(const uint8_t* data, uint32_t width, uint32_t height);
    void setSize(IVec2 new_size);
    void setBorderless(bool borderless);
    void setResizable(bool resizable);
    void setAspectRatioLock(int width, int height);
    void clearAspectRatioLock();
    void setCursor(CursorShape type);
    void setRefreshRateLimit(float milliseconds);

    IVec2 getSize() const;
    bool isMinimised() const;
    bool hasTransparentFramebuffer() const;
    bool isClosing() const;

    void writeClipboard(const std::string& value);
    std::string readClipboard();

    Context spawnChild(bool modal);

    void update();
    void requestClose();
    void rejectClose();

    Graphics getGraphics() const;
    Input getInput() const;
    Metrics getMetrics() const;

    template<typename T> T createWidget();

private:
    Context_t(bool transparent_framebuffer, std::weak_ptr<Context_t> parent = {});

    bool doWindowEvents();
    void doInput();
    void doWidgetUpdate();
    void doAudio();
    void doGraphics();

    void advanceFocus();
    void recedeFocus();
    void makeFocus(Widget w);

    static void keyFunction(GLFWwindow* window, int key, int scancode, int action, int mods);
    static void charFunction(GLFWwindow* window, unsigned int codepoint);
    static void mouseFunction(GLFWwindow* window, int button, int action, int mods);
    static void scrollFunction(GLFWwindow* window, double xoffset, double yoffset);
};

template<typename T> inline T Context_t::createWidget()
{
    T widget = T(new typename T::element_type());
    allocated_widgets.push_back(static_cast<Widget>(widget));
    widget->finaliseInit(widget, weak_self);
    widget->setParent(root_widget);
    static_cast<Widget>(widget)->construct();
    widget->is_constructed = true;
    return widget;
}

} // namespace rgk
