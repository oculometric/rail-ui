#pragma once

#include "rgk_fwd.hpp"
#include "vector.hpp"

#include <functional>
#include <queue>
#include <set>

namespace rgk
{

/**
 * \defgroup input
 * @{
 */

/**
 * @brief enumerates modifier key bitflags for `InputEvent`s
 */
enum InputModifier : uint8_t
{
    MODIFIER_NONE  = 0,        ///< no modifier keys
    MODIFIER_SHIFT = (1 << 0), ///< shift (left or right)
    MODIFIER_CTRL  = (1 << 1), ///< control (left or right)
    MODIFIER_ALT   = (1 << 2), ///< alt/option (left or right)
    MODIFIER_SUPER = (1 << 3), ///< super/command/windows
    MODIFIER_CAPS  = (1 << 4), ///< caps lock currently applied
    MODIFIER_NUM   = (1 << 5), ///< num lock currently applied

    MODIFIER_PRESSED = (1 << 6), ///< indicates the key started being pressed in this event
    MODIFIER_HELD    = (1 << 7), ///< indicates the key is being held/repeated
};

inline InputModifier operator|(InputModifier a, InputModifier b)
{ return static_cast<InputModifier>(static_cast<uint8_t>(a) | static_cast<uint8_t>(b)); }

inline InputModifier operator&(InputModifier a, InputModifier b)
{ return static_cast<InputModifier>(static_cast<uint8_t>(a) & static_cast<uint8_t>(b)); }

inline InputModifier operator~(InputModifier a)
{ return static_cast<InputModifier>(~static_cast<uint8_t>(a)); }

/**
 * @brief enumerates `InputEvent` values mouse buttons for special keys
 *
 * numbered mouse button keys may vary depending on hardware.
 */
enum InputButtonValue : uint32_t
{
    KEY_NONE = 0, ///< no key is pressed (null)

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
};

/**
 * @brief encapsulates the value (mouse button, keys, unicodes) attached to an `InputEvent`
 *
 * provides a bunch of constructors, comparators, and utility methods for convenience.
 */
struct InputButton
{
    InputButtonValue value = KEY_NONE; ///< the underlying button value

    InputButton() : value(KEY_NONE) {}
    InputButton(InputButtonValue v) : value(v) {}
    InputButton(int i) : value(static_cast<InputButtonValue>(i)) {}
    InputButton(unsigned int i) : value(static_cast<InputButtonValue>(i)) {}
    InputButton(char c) : value(static_cast<InputButtonValue>(c)) {}

    bool operator==(const InputButton& other) const;
    bool operator<(const InputButton& other) const;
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
};

/**
 * @brief describes an input action/event
 */
struct InputEvent final
{
    InputButton key         = KEY_NONE;      ///< key, button, or unicode value of the event
    InputModifier modifiers = MODIFIER_NONE; ///< modifier keys and pressed/held state
    bool is_unicode_point   = false;         ///< determines how the key should be interpreted
    uint64_t time           = 0;             ///< nanoseconds time when the event was received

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
class Shortcut_t final
{
    friend class Input_t;

private:
    std::weak_ptr<Input_t> owner;               ///< input context which owns this shortcut
    InputButton trigger_key    = KEY_NONE;      ///< key event which will be matched to trigger the callback
    InputModifier trigger_mods = MODIFIER_NONE; ///< modifier keys which must be matched to trigger
    std::function<bool()> trigger_condition;    ///< optional predicate which is checked before triggering
    std::function<void()> callback;             ///< callback function called when the shortcut triggers

public:
    Shortcut_t& operator=(const Shortcut_t&) = delete;
    Shortcut_t(const Shortcut_t&)            = delete;
    ~Shortcut_t();

    // TODO: DOCUMENTATION HERE ===========================================================================
    void configure(InputButton trigger, InputModifier mods, std::function<void()> callback_func,
        std::function<bool()> condition = nullptr);
    void setTrigger(InputButton trigger, InputModifier mods);
    void setCallback(std::function<void()> callback_func);
    void setCondition(std::function<bool()> condition);

    void fire(bool override_condition = true);

private:
    Shortcut_t(std::weak_ptr<Input_t> context);

    bool check(const InputEvent& event);
};

class Input_t final
{
    friend class Context_t;
    friend class Shortcut_t;

private:
    std::weak_ptr<Input_t> weak_self;
    std::weak_ptr<Context_t> owner; // overall context which owns this input context
    FVec2 mouse_position_last = FVec2{ 0, 0 };
    FVec2 mouse_delta         = FVec2{ 0, 0 };
    FVec2 scroll_delta        = FVec2{ 0, 0 };
    FVec2 scroll_delta_last   = FVec2{ 0, 0 };
    std::deque<InputEvent> pending_events;
    std::set<InputButton> currently_held_buttons;
    std::vector<std::weak_ptr<Shortcut_t>> allocated_shortcuts;

public:
    Input_t& operator=(const Input_t&) = delete;
    Input_t(const Input_t&)            = delete;
    ~Input_t()                         = default;

    FVec2 getMousePosition() const;
    bool isButtonDown(InputButton button) const;

    FVec2 getMouseDelta() const;
    float getScrollDelta() const;
    InputEvent wasButtonPressed(InputButton button) const;
    InputEvent wasButtonReleased(InputButton button) const;

    Shortcut createShortcut();

    InputEvent getNextEvent();

    void clearQueue();

private:
    static Input create(std::weak_ptr<Context_t> context);
    Input_t(std::weak_ptr<Context_t> context);

    void submitEvent(InputEvent event);
    void submitScroll(FVec2 scroll);
    void update(FVec2 mouse_position);
};

/**@}*/

} // namespace rgk
