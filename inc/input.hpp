#pragma once

#include "rail_fwd.hpp"
#include "vector.hpp"

#include <functional>
#include <queue>
#include <set>

namespace rail
{

/**
 * @addtogroup input
 * @{
 */

/**
 * @brief enumerates modifier key bitflags for `IEvent`s
 */
enum IModifier : uint8_t
{
    MODIFIER_NONE  = 0,        ///< no modifier keys
    MODIFIER_SHIFT = (1 << 0), ///< shift (left or right)
    MODIFIER_CTRL  = (1 << 1), ///< control (left or right)
    MODIFIER_ALT   = (1 << 2), ///< alt/option (left or right)
    MODIFIER_SUPER = (1 << 3), ///< super/command/windows
    MODIFIER_CAPS  = (1 << 4), ///< caps lock currently applied
    MODIFIER_NUM   = (1 << 5), ///< num lock currently applied
    MODIFIER_ALL   = MODIFIER_SHIFT | MODIFIER_CTRL | MODIFIER_ALT | MODIFIER_SUPER,

    MODIFIER_PRESSED = (1 << 6), ///< indicates the key started being pressed in this event
    MODIFIER_HELD    = (1 << 7), ///< indicates the key is being held/repeated
};

///< @cond
inline IModifier operator|(IModifier a, IModifier b)
{ return static_cast<IModifier>(static_cast<uint8_t>(a) | static_cast<uint8_t>(b)); }
inline IModifier operator&(IModifier a, IModifier b)
{ return static_cast<IModifier>(static_cast<uint8_t>(a) & static_cast<uint8_t>(b)); }
inline IModifier operator~(IModifier a) { return static_cast<IModifier>(~static_cast<uint8_t>(a)); }
///< @endcond

/**
 * @brief enumerates `IEvent` values mouse buttons for special keys
 *
 * numbered mouse button keys may vary depending on hardware.
 */
enum IButtonValue : uint32_t
{
    KEY_NONE = 0, ///< no key is pressed (null)

    ///< @cond
    KEY_ESCAPE        = 256,
    KEY_ENTER         = 257,
    KEY_TAB           = 258,
    KEY_BACKSPACE     = 259,
    KEY_INSERT        = 260,
    KEY_DELETE        = 261,
    KEY_RIGHT         = 262,
    KEY_LEFT          = 263,
    KEY_DOWN          = 264,
    KEY_UP            = 265,
    KEY_PAGE_UP       = 266,
    KEY_PAGE_DOWN     = 267,
    KEY_HOME          = 268,
    KEY_END           = 269,
    KEY_CAPS_LOCK     = 280,
    KEY_SCROLL_LOCK   = 281,
    KEY_NUM_LOCK      = 282,
    KEY_PRINT_SCREEN  = 283,
    KEY_PAUSE         = 284,
    KEY_F1            = 290,
    KEY_F2            = 291,
    KEY_F3            = 292,
    KEY_F4            = 293,
    KEY_F5            = 294,
    KEY_F6            = 295,
    KEY_F7            = 296,
    KEY_F8            = 297,
    KEY_F9            = 298,
    KEY_F10           = 299,
    KEY_F11           = 300,
    KEY_F12           = 301,
    KEY_F13           = 302,
    KEY_F14           = 303,
    KEY_F15           = 304,
    KEY_F16           = 305,
    KEY_F17           = 306,
    KEY_F18           = 307,
    KEY_F19           = 308,
    KEY_F20           = 309,
    KEY_F21           = 310,
    KEY_F22           = 311,
    KEY_F23           = 312,
    KEY_F24           = 313,
    KEY_F25           = 314,
    KEY_KP_0          = 320,
    KEY_KP_1          = 321,
    KEY_KP_2          = 322,
    KEY_KP_3          = 323,
    KEY_KP_4          = 324,
    KEY_KP_5          = 325,
    KEY_KP_6          = 326,
    KEY_KP_7          = 327,
    KEY_KP_8          = 328,
    KEY_KP_9          = 329,
    KEY_KP_DECIMAL    = 330,
    KEY_KP_DIVIDE     = 331,
    KEY_KP_MULTIPLY   = 332,
    KEY_KP_SUBTRACT   = 333,
    KEY_KP_ADD        = 334,
    KEY_KP_ENTER      = 335,
    KEY_KP_EQUAL      = 336,
    KEY_LEFT_SHIFT    = 340,
    KEY_LEFT_CONTROL  = 341,
    KEY_LEFT_ALT      = 342,
    KEY_LEFT_SUPER    = 343,
    KEY_RIGHT_SHIFT   = 344,
    KEY_RIGHT_CONTROL = 345,
    KEY_RIGHT_ALT     = 346,
    KEY_RIGHT_SUPER   = 347,
    KEY_MENU          = 348,

    MOUSE_LEFT   = 1000,
    MOUSE_RIGHT  = 1001,
    MOUSE_MIDDLE = 1002,
    MOUSE_4      = 1003,
    MOUSE_5      = 1004,
    MOUSE_6      = 1005,
    MOUSE_7      = 1006,
    MOUSE_8      = 1007,
    ///< @endcond
};

/**
 * @brief encapsulates the value (mouse button, keys, unicodes) attached to an `IEvent`
 *
 * provides a bunch of constructors, comparators, and utility methods for convenience.
 */
struct IButton
{
    IButtonValue value = KEY_NONE; ///< the underlying button value

    IButton() : value(KEY_NONE) {}

    ///< @cond
    IButton(IButtonValue v) : value(v) {}
    IButton(int i) : value(static_cast<IButtonValue>(i)) {}
    IButton(unsigned int i) : value(static_cast<IButtonValue>(i)) {}
    IButton(char c) : value(static_cast<IButtonValue>(c)) {}

    bool operator==(const IButton& other) const;
    bool operator<(const IButton& other) const;
    ///< @endcond

    /**
     * @brief determines if the value is a visible text key within ASCII
     *
     * @returns `true` if the value is a visible ASCII text key, otherwise `false`
     */
    bool isTextKey() const;
    /**
     * @brief determines if the value is a mouse button
     *
     * @returns `true` if the value is a mouse button, otherwise `false`
     */
    bool isMouseButton() const;
    /**
     * @brief generates an uppercased version of the key
     *
     * @returns uppercase version if the event was an alphabetic key, or the existing event
     */
    IButton uppercase() const;
};

///< @cond
inline bool IButton::operator==(const IButton& other) const { return other.value == value; }

inline bool IButton::operator<(const IButton& other) const { return other.value < value; }
///< @endcond

/**
 * @brief describes an input action/event
 */
struct IEvent final
{
    IButton key           = KEY_NONE;      ///< key, button, or unicode value of the event
    IModifier modifiers   = MODIFIER_NONE; ///< modifier keys and pressed/held state
    bool is_unicode_point = false;         ///< determines how the key should be interpreted
    uint64_t time         = 0;             ///< nanoseconds time when the event was received

    /**
     * @brief checks whether the event was real and valid
     *
     * invalid (dummy) events can be returned by some `Input_t` functions.
     *
     * @returns `false` if this is a dummy/blank event, or `true` otherwise
     */
    bool isValid() const;
    /**
     * @brief checks if the event was a started-being-pressed action
     *
     * @returns `true` if the key/button just started to be pressed down, otherwise `false`
     */
    bool isPressed() const;
    /**
     * @brief checks if the event is a key-repeat action
     *
     * @returns `true` if the key is being held down and the repeat event is firing, otherwise `false`
     */
    bool isRepeating() const;
    /**
     * @brief checks is the event is a unicode character input action
     *
     * @returns `true` if the event is a UTF8 unicode character, or `false` for regular events
     */
    bool isUnicodeEvent() const;
};

/**
 * @brief describes a context-global shortcut binding with a callback
 *
 * should always be handled via a smart pointer. constructed by calling `Input_t::createShortcut`.
 */
class IShortcut_t final
{
    friend class Input_t;

private:
#if RAIL_ENABLE_INPUT
    std::weak_ptr<Input_t> owner;            ///< input context which owns this shortcut
    IButton trigger_key    = KEY_NONE;       ///< key event which will be matched to trigger the callback
    IModifier trigger_mods = MODIFIER_NONE;  ///< modifier keys which must be matched to trigger
    std::function<bool()> trigger_condition; ///< optional predicate which is checked before triggering
    std::function<void()> callback;          ///< callback function called when the shortcut triggers
#endif

public:
    IShortcut_t& operator=(const IShortcut_t&) = delete;
    IShortcut_t(const IShortcut_t&)            = delete;
    ~IShortcut_t();

    /**
     * @brief setup trigger conditions and callback
     *
     * if the specified trigger key is pressed, while the specified modifier keys are held down, and the
     * condition predicate evaluates to `true`, then the callback function will be executed.
     *
     * @param trigger key which is matched for triggering the shortcut
     * @param mods modifier keys which must be held in addition to the trigger key
     * @param callback_func code to execute when the triggering conditions are met
     * @param condition additional predicate for the callback function being fired
     */
    void configure(IButton trigger, IModifier mods, std::function<void()> callback_func,
        std::function<bool()> condition = nullptr);
    /**
     * @brief sets the trigger key and modifiers required for the shortcut to fire
     *
     * @param trigger key which is matched for triggering the shortcut
     * @param mods modifier keys which must be held in addition to the trigger key
     */
    void setTrigger(IButton trigger, IModifier mods);
    /**
     * @brief sets the callback function to be exected when the triggering conditions are met
     *
     * if the specified trigger key is pressed, while the specified modifier keys are held down, and the
     * condition predicate evaluates to `true`, then the callback function will be executed.
     *
     * @param callback_func function pointer or lambda to execute
     */
    void setCallback(std::function<void()> callback_func);
    /**
     * @brief sets an additional predicate condition for deciding whether to trigger the shortcut
     *
     * if this parameter is specified, before the shortcut can be fired the condition function must return
     * `true`. if no condition function is specified then the shortcut will always fire when the trigger key
     * and modifiers are matched.
     *
     * @param condition predicate function
     */
    void setCondition(std::function<bool()> condition);

    /**
     * @brief fires the callback function associated with the shortcut
     *
     * @param override_condition if `true`, the callback function will be executed immediately, otherwise
     * the predicate function will first be checked and the callback will only execute if the predicate
     * returns `true`
     */
    void fire(bool override_condition = true);

private:
    IShortcut_t(std::weak_ptr<Input_t> context);

    /**
     * @brief checks if a given `IEvent` matches the triggering conditions
     *
     * the event will only be matched if it is not a unicode event, and the button value matches the trigger
     * key, and the modifier flags exactly match the trigger modifiers. if the event is matched
     * successfully, `fire(false)` is called and `true` is returned.
     *
     * @param event input event to match against
     * @returns `true` if the input event matched the trigger conditions and should be considered consumed,
     * otherwise `false`
     */
    bool check(const IEvent& event);
};

/**
 * @brief handles all rendering activity for a UI `Context_t`
 *
 * should always be handled via a smart pointer. initialised internally upon creating a context.
 */
class Input_t final
{
    friend class Context_t;
    friend class IShortcut_t;

private:
#if RAIL_ENABLE_INPUT
    std::weak_ptr<Input_t> weak_self;          ///< self reference so shortcuts can know who we are
    std::weak_ptr<Context_t> owner;            ///< overall context which owns this input context
    FVec2 mouse_position_last = FVec2{ 0, 0 }; ///< mouse position last frame for calculating delta
    FVec2 mouse_delta         = FVec2{ 0, 0 }; ///< mouse movement since last frame
    FVec2 scroll_delta        = FVec2{ 0, 0 }; ///< scrollwheel movement accumulated this frame
    FVec2 scroll_delta_last   = FVec2{ 0, 0 }; ///< scrollwheel movement since last frame
    std::deque<IEvent> pending_events;         ///< used for tracking events which accuulated this frame
    std::set<IButton> currently_held_buttons;  ///< set of keys/buttons currently known to be pressed
    std::vector<std::weak_ptr<IShortcut_t>> allocated_shortcuts; ///< all shortcuts currently known about by
                                                                 ///< this input context; shortcuts remove
                                                                 ///< themselves when deallocated
#endif

public:
    Input_t& operator=(const Input_t&) = delete;
    Input_t(const Input_t&)            = delete;
    ~Input_t()                         = default;

    /**
     * @brief queries the current mouse position
     *
     * @returns mouse position in pixels relative to window top left
     */
    FVec2 getMousePosition() const;
    /**
     * @brief checks if a specific button or key is currently pressed down
     *
     * @param button key or button to check for
     * @returns `true` if the specified `IButton` is down, otherwise `false`
     */
    bool isButtonDown(IButton button) const;

    /**
     * @brief queries how far the mouse moved since the last frame
     *
     * @returns mouse distance moved in pixels
     */
    FVec2 getMouseDelta() const;
    /**
     * @brief queries vertical scroll distance since the last frame
     *
     * @returns scroll distance in pixels
     */
    float getScrollDelta() const;
    /**
     * @brief checks if a button started being pressed down this frame
     *
     * @param button key or button value to query for
     * @returns the corresponding `IEvent` if the button was pressed down this frame, otherwise a blank
     * event
     */
    IEvent wasButtonPressed(IButton button) const;
    /**
     * @brief checks if a button stopped being pressed down this frame
     *
     * @param button key or button value to query for
     * @returns the corresponding `IEvent` if the button was released this frame, otherwise an invalid
     * event
     */
    IEvent wasButtonReleased(IButton button) const;

    /**
     * @brief initialises a new `IShortcut_t` owned by this input context
     *
     * allocated shortcuts will always be checked, and always by this input context.
     *
     * @returns newly created blank shortcut
     */
    IShortcut createShortcut();

    /**
     * @brief pulls the next available input event from the queue
     *
     * the event is removed from the queue (consumed) in the process. the return value of the function
     * should be checked using `IEvent::isValid`.
     *
     * @returns the next event, or an invalid event if there is none available
     */
    IEvent getNextEvent();
    /**
     * @brief clears all input events in the event queue
     */
    void clearQueue();

private:
    /**
     * @brief initialises a new `Input_t` object
     *
     * the constructor must not be used, as the resulting input context will not be fully initialised.
     *
     * @param context UI `Context_t` which owns this input context
     * @returns fully initialised `Input` context belonging to the specified UI context
     */
    static Input create(std::weak_ptr<Context_t> context);

    Input_t(std::weak_ptr<Context_t> context);

    /**
     * @brief adds an input event to the queue
     *
     * should only be called by the owning `Context_t` to deliver window events.
     *
     * @param event description of the input event that ocurred
     */
    void submitEvent(IEvent event);
    /**
     * @brief adds a scroll vector to the accumulating total for this frame
     *
     * should only be called by the owning `Context_t` to deliver scroll events.
     *
     * @param scroll horizontal and vertical scroll delta
     */
    void submitScroll(FVec2 scroll);
    /**
     * @brief ticks the input context over to the next frame
     *
     * input events are organised and shortcuts are processed, and the mouse position, delta, and scroll
     * delta are updated.
     *
     * @param mouse_position new position of the mouse cursor this frame, relative to the window top left
     */
    void update(FVec2 mouse_position);
};

/**@}*/

} // namespace rail
