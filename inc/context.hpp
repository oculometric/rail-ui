#pragma once

#include "input.hpp"
#include "rail_fwd.hpp"
#include "vector.hpp"
#include "widget.hpp"

#include <array>
#include <chrono>
#include <functional>
#include <string>

struct GLFWwindow;
struct GLFWcursor;

namespace rail
{

/**
 * @addtogroup context
 * @{
 */

Context initialise(bool transparent_window);

/**
 * @brief enumerates available mouse cursor glyphs
 */
enum CCursor : uint8_t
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

inline bool operator<(const std::weak_ptr<Widget_t>& a, const std::weak_ptr<Widget_t>& b)
{ return *reinterpret_cast<const void* const*>(&a) < *reinterpret_cast<const void* const*>(&b); }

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
    bool is_modal                    = false;          ///< this context is modal and keeps its parent open
    bool is_resizable                = true;

    float refresh_rate_limit = 0.0f;                                ///< minimum frame time to target
    std::chrono::high_resolution_clock::time_point last_frame_time; ///< time at the end of the last frame

    std::weak_ptr<Context_t> parent_context; ///< parent context (window) if any
    std::vector<Context> child_contexts;     ///< owned child contexts

    Graphics graphics_module; ///< graphical context which performs rendering for this UI context
#if RAIL_VULKAN_BACKEND
    APIObject vk_surface = nullptr;
#endif
    Input input_module;      ///< input context which handles interaction for this UI context
    Metrics metrics_manager; ///< metrics manager which tracks performance for this UI context
    // Audio audio_module; ///< TOOO: audio context which performs sounds for this UI context

    Widget root_widget; ///< top of the UI hierarchy
    uint32_t temp;
    std::set<std::weak_ptr<Widget_t>> allocated_widgets;    ///< all widgets currently known about by this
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

    /**
     * @brief updates the title of the window
     *
     * @param new_title text to be used for the title
     */
    void setTitle(const std::string& new_title);
    /**
     * @brief updates the icon of the window
     *
     * @param data pointer to RGBA8 pixel data
     * @param width horizontal size of the data in pixels
     * @param height vertical size of the data in pixels
     */
    void setIcon(const uint8_t* data, uint32_t width, uint32_t height);
    /**
     * @brief sets the size of the window
     *
     * the actual resulting window size may differ due to platform or screen restrictions.
     *
     * @param new_size desired window size in pixels
     */
    void setSize(IVec2 new_size);
    /**
     * @brief toggles whether the window is displayed with decorations
     *
     * on some platforms, this causes the user to no longer be able to move and resize the window.
     *
     * @param borderless if `true`, window decorations are disabled, otherwise they are shown
     */
    void setBorderless(bool borderless);
    /**
     * @brief toggles whether the window can be resized by the user
     *
     * @param resizable if `true`, the user is allowed to resize the window, otherwise the window can only
     * be resized via `setSize`
     */
    void setResizable(bool resizable);
    /**
     * @brief locks the size of the window to follow a specified aspect ratio
     *
     * @param width ratio factor representing the width
     * @param height ratio factor representing the height
     */
    void setAspectRatioLock(int width, int height);
    /**
     * @brief resets the window aspect ratio restriction
     */
    void clearAspectRatioLock();
    /**
     * @brief sets the cursor shape to be displayed
     *
     * this will usually be overridden by the whims and demands of the widget hierarchy and should not be
     * used.
     *
     * @param type enum value for the shape of cursor desired
     */
    void setCursor(CCursor type);
    /**
     * @brief limits the minimum amount of time which can pass from one context update to the next
     *
     * this works based on the round-trip time, from the end of one `update` call to the end of the next.
     * specifying a non-zero value limits the rate at which the UI will try to update, by waiting out the
     * remainder of the requested duration of the round-trip time (i.e. the time taken for your update code
     * to run, then all the internal update code). if the round-trip time is already more than the requested
     * refresh rate target, we return immediately.
     *
     * @param milliseconds target frame-time in milliseconds
     */
    void setRefreshRateLimit(float milliseconds);

    /**
     * @brief queries the current size of the area usable by the UI tree
     *
     * @returns size of the framebuffer in pixels
     */
    IVec2 getSize() const;
    void runCallbacks();
    /**
     * @brief checks if the window is actually visible onscreen currently
     *
     * @returns `true` if the window is minimised or otherwise hidden, or `false` if the window is visible
     */
    bool isMinimised() const;
    /**
     * @brief queries if the framebuffer is transparent
     *
     * @returns `true` if the window has a transparent framebuffer, or `false` if the window is opaque
     */
    bool hasTransparentFramebuffer() const;
    /**
     * @brief checks if the window is waiting to close
     *
     * this flag can be set by the program using `requestClose`. if you want to ignore the request for the
     * window to close (either coming from the user clicking the X or from somewhere else in the program)
     * and continue execution instead, you should call `rejectClose` to reset the flag.
     *
     * @returns `true` if the user or the program requested exit, otherwise `false`
     */
    bool isClosing() const;
    /**
     * @brief requests that the context should close
     *
     * equivalent to the user pressing the close button on the window or using ALT+F4, etc.
     */
    void requestClose();
    /**
     * @brief ignores the waiting-to-close flag and clears it
     *
     * useful for aborting a window-close event, such as if you want to ensure the user's changes are saved,
     * etc.
     */
    void rejectClose();

    /**
     * @brief stores a string into the system clipboard
     *
     * @param value text value to write into the clipboard
     */
    void writeClipboard(const std::string& value);
    /**
     * @brief retrieves the current contents of the system clipboard
     *
     * @returns value stored in the clipboard, or an empty string if there was no text-convertible value
     */
    std::string readClipboard();

    /**
     * @brief constructs a new window as a child of the current one
     *
     * @param modal if `true`, the created child window will block its parent from closing until it has also
     * closed
     * @returns new context as a child of this context
     */
    Context spawnChild(bool modal);

    /**
     * @brief executes a complete update of the UI context
     *
     * this runs several operations internally:
     * - check for window events
     * - check for and process input events
     * - tick the widget hierarchy and deliver input events
     * - update audio clips
     * - render graphics
     */
    void update();

    /**
     * @brief fetches the graphics context handle
     *
     * @returns graphics context owned by this UI context
     */
    Graphics getGraphics() const;
#if RAIL_VULKAN_BACKEND
    APIObject getSurface() const;
#endif
    /**
     * @brief fetches the input context handle
     *
     * @returns input context owned by this UI context
     */
    Input getInput() const;
    /**
     * @brief fetches the metrics manager handle
     *
     * @returns metrics manager owned by this UI context
     */
    Metrics getMetrics() const;

    /**
     * @brief constructs a new `Widget_t` as part of this UI hierarchy and context
     *
     * widgets must belong to a UI context, in order to have access to the input and rendering contexts
     * associated. widgets can be arranged into a hierarchy using `Widget_t::setParent` and
     * `Widget_t::addChild`, but they must be created first via this creation function.
     *
     * the template parameter for this function allows you to choose what type of widget you're
     * constructing. this must be the **encapsaulted** type, (i.e. already inside a smart pointer template).
     * for example, you would call `createWidget<Button>()`, not `createWidget<Button_t>()`.
     *
     * @returns newly initialised widget belonging to the current context
     */
    template<typename T> T createWidget();

    template<typename T> T findWidget(const std::string& name) const;

    ScreenplayLoader createLoader();

private:
    Context_t(bool transparent_framebuffer, std::weak_ptr<Context_t> parent = {});

    void initWindow();
    void initGraphicsAPI();
    void destroyWindow();

    /**
     * @brief checks for window updates and runs updates for child contexts
     *
     * @returns `true` if the current context or one of its children is modal, otherwise `false`
     */
    bool doWindowEvents();
    /**
     * @brief checks for and handles input events
     */
    void doInput();
    /**
     * @brief ticks the widget hierarchy, sending input events and re-drawing them if needed
     */
    void doWidgetUpdate();
    /**
     * @brief progresses audio clip rendering
     */
    void doAudio();
    /**
     * @brief performs visual rendering
     */
    void doGraphics();

    /**
     * @brief try to find the next focusable element in the UI hierarchy
     *
     * respects `Widget_t::isFocusable` and so on. if there's nothing else to focus on, we loop back to the
     * top.
     *
     * focus is advanced by first stepping into the first focusable child widget. if there isn't one, then
     * we step to our next sibling. if there are no more siblings, then we step up to our parent's next
     * sibling (continuing until we find something focusable).
     */
    void advanceFocus();
    /**
     * @brief try to find the previous focusable element in the UI hierarchy
     *
     * follows the same rules and behaviours as advance focus, so calling `advanceFocus` and then
     * `recedeFocus` should *always* result in being back where you started.
     */
    void recedeFocus();
    /**
     * @brief jump current focus to the given `Widget`
     *
     * automatically notifies previous focus and next focus about changes in focus state. if the target is
     * not focusable, focus will be cleared.
     *
     * @param w widget which should gain focus
     */
    void makeFocus(Widget w);

    void createWidgetInner(Widget widget);
    Widget findWidgetInner(const std::string& name) const;

    static void keyFunction(GLFWwindow* window, int key, int scancode, int action, int mods) noexcept;
    static void charFunction(GLFWwindow* window, unsigned int codepoint) noexcept;
    static void mouseFunction(GLFWwindow* window, int button, int action, int mods) noexcept;
    static void scrollFunction(GLFWwindow* window, double xoffset, double yoffset) noexcept;
};

template<typename S> struct is_shared_ptr : std::false_type
{
};
template<typename S> struct is_shared_ptr<std::shared_ptr<S>> : std::true_type
{
};

template<typename T> inline T Context_t::createWidget()
{
    static_assert(is_shared_ptr<T>::value == true, "template parameter T must be a smart pointer type");
    static_assert(std::is_base_of_v<Widget_t, typename T::element_type> == true,
        "template parameter T must encapsulate a subclass of rail::Widget_t");

    T widget = T(new typename T::element_type());
    createWidgetInner(static_cast<Widget>(widget));
    return widget;
}

template<typename T> inline T Context_t::findWidget(const std::string& name) const
{
    static_assert(is_shared_ptr<T>::value == true, "template parameter T must be a smart pointer type");
    static_assert(std::is_base_of_v<Widget_t, typename T::element_type> == true,
        "template parameter T must encapsulate a subclass of rail::Widget_t");

    Widget generic = findWidgetInner(name);
    if (generic) return std::static_pointer_cast<typename T::element_type>(generic);
    return nullptr;
}

/**@}*/

} // namespace rail
