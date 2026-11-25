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

/**
 * \defgroup context
 * @{
 */

/**
 * @brief enumerates available mouse cursor glyphs
 */
enum CursorShape : uint8_t
{
    CURSOR_NORMAL,            ///< regular cursor
    CURSOR_RESIZE_HORIZONTAL, ///< horizontal resize arrows
    CURSOR_RESIZE_VERTICAL,   ///< vertical resize arrows
    CURSOR_RESIZE_TLBR,       ///< top-left to bottom-right resize arrows
    CURSOR_RESIZE_BLTR,       ///< bottom-left to top-right resize arrows
    CURSOR_TEXT,              ///< I-beam text cursor
    CURSOR_CROSSHAIR,         ///< plus-shaped crosshair
    CURSOR_HAND,              ///< grabby hand
    CURSOR_BUSY,              ///< loading wheel or sand-timer cursor
    CURSOR_DONT_CARE          ///< special enum value used to specify that no specific cursor is desired
};

/**
 * @brief manages a complete UI graphical, input, and audio context
 *
 * should always be handled via a smart pointer. initialised internally upon creating a context. provides
 * everything needed to build interactive UI within a platform-native window.
 */
class Context_t final
{
    friend class Widget_t;

private:
    std::weak_ptr<Context_t> weak_self; ///< self reference so other objects can know who we are

    GLFWwindow* window = nullptr;                      ///< platform window handle
    IVec2 window_size  = { 0, 0 };                     ///< size of the framebuffer in pixels
    std::array<GLFWcursor*, CURSOR_DONT_CARE> cursors; ///< pre-allocated cursor handles
    bool has_transparent_framebuffer = false;          ///< if `true` the framebuffer is transparent
    bool window_should_close         = false;          ///< if `true` the user or application wants to exit
    bool window_is_minimised         = false;          ///< if `true` the window is not visible onscreen

    float refresh_rate_limit = 0.0f;                                ///< minimum frame time to target
    std::chrono::high_resolution_clock::time_point last_frame_time; ///< time at the end of the last frame

    std::weak_ptr<Context_t> parent_context; ///< parent context (window) if any
    bool is_modal = false;                   ///< this context is modal and keeps its parent open
    std::vector<Context> child_contexts;     ///< owned child contexts

    Graphics graphics_module; ///< graphical context which performs rendering for this UI context
    Input input_module;       ///< input context which handles interaction for this UI context
    Metrics metrics_manager;  ///< metrics manager which tracks performance for this UI context
    // Audio audio_module; ///< TOOO: audio context which performs sounds for this UI context

    Widget root_widget;                                     ///< top of the UI hierarchy
    std::vector<std::weak_ptr<Widget_t>> allocated_widgets; ///< all widgets currently known about by this
                                                            ///< context; widgets remove themselves when
                                                            ///< deallocated
    std::weak_ptr<Widget_t> focused_widget;                 ///< widget currently in active focus, if any
    std::weak_ptr<Widget_t> last_under_cursor;              ///< widget under the cursor last frame, if any
    FVec2 mouse_down_positions[(MOUSE_8 - MOUSE_LEFT) + 1]; ///< position of the cursor when each mouse
                                                            ///< button last started being pressed down
    std::weak_ptr<Widget_t> mouse_down_widgets[(MOUSE_8 - MOUSE_LEFT) + 1]; ///< widget under the cursor
                                                                            ///< when each mouse button
                                                                            ///< last started being pressed
                                                                            ///< down

public:
    /**
     * @brief initialises a new `Context_t` object
     *
     * the constructor must not be used, as the resulting context will not be fully initialised.
     *
     * @param transparent_framebuffer if `true`, the context will try to create a transparent window and
     * framebuffer
     * @returns fully initialised `Context` which can be used for UI building
     */
    static Context create(bool transparent_framebuffer);
    Context_t& operator=(const Context_t&) = delete;
    Context_t(const Context_t&)            = delete;
    ~Context_t();

    // TODO: HERE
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

/**@}*/

} // namespace rgk
