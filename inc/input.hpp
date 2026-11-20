#pragma once

#include "rgk_fwd.hpp"
#include "vector.hpp"

#include <functional>
#include <queue>
#include <set>

namespace rgk
{

enum InputModifier : uint8_t
{
    MODIFIER_NONE  = 0b000000,
    MODIFIER_SHIFT = 0b000001,
    MODIFIER_CTRL  = 0b000010,
    MODIFIER_ALT   = 0b000100,
    MODIFIER_SUPER = 0b001000,
    MODIFIER_CAPS  = 0b010000,
    MODIFIER_NUM   = 0b100000,

    MODIFIER_PRESSED = 0b1000000,
    MODIFIER_HELD    = 0b10000000,
};

inline InputModifier operator|(InputModifier a, InputModifier b)
{ return static_cast<InputModifier>(static_cast<uint8_t>(a) | static_cast<uint8_t>(b)); }

inline InputModifier operator&(InputModifier a, InputModifier b)
{ return static_cast<InputModifier>(static_cast<uint8_t>(a) & static_cast<uint8_t>(b)); }

inline InputModifier operator~(InputModifier a)
{ return static_cast<InputModifier>(~static_cast<uint8_t>(a)); }

enum InputButtonValue : uint32_t
{
    KEY_NONE = 0,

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

struct InputButton
{
    InputButtonValue value = KEY_NONE;

    InputButton() : value(KEY_NONE) {}
    InputButton(InputButtonValue v) : value(v) {}
    InputButton(int i) : value(static_cast<InputButtonValue>(i)) {}
    InputButton(unsigned int i) : value(static_cast<InputButtonValue>(i)) {}
    InputButton(char c) : value(static_cast<InputButtonValue>(c)) {}

    bool operator==(const InputButton& other) const { return other.value == value; }
    bool operator<(const InputButton& other) const { return other.value < value; }
    bool isTextKey() const { return value >= 33 && value <= 126; }
    bool isMouseButton() const { return value >= MOUSE_LEFT && value <= MOUSE_8; }
};

struct InputEvent final
{
    InputButton key         = KEY_NONE;
    InputModifier modifiers = MODIFIER_NONE;
    bool is_unicode_point   = false;
    uint64_t time           = 0;

    bool isValid() const { return key.value != KEY_NONE; }
    bool isPressed() const { return modifiers & MODIFIER_PRESSED; }
    bool isRepeating() const { return modifiers & MODIFIER_HELD; }
    bool isUnicodeEvent() const { return is_unicode_point; }
};

class Shortcut_t final
{
    friend class Input_t;

private:
    std::weak_ptr<Input_t> owner;

    InputButton trigger_key    = KEY_NONE;
    InputModifier trigger_mods = MODIFIER_NONE;
    std::function<bool()> trigger_condition;

    std::function<void()> callback;

public:
    Shortcut_t& operator=(const Shortcut_t&) = delete;
    Shortcut_t(const Shortcut_t&)            = delete;
    ~Shortcut_t();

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

} // namespace rgk
