#include "input.hpp"

#include "context.hpp"
#include "metrics.hpp"

using namespace rgk;

///< @cond
bool InputButton::operator==(const InputButton& other) const { return other.value == value; }

bool InputButton::operator<(const InputButton& other) const { return other.value < value; }
///< @endcond

bool InputButton::isTextKey() const { return value >= '!' && value <= '~'; }

bool InputButton::isMouseButton() const { return value >= MOUSE_LEFT && value <= MOUSE_8; }

InputButton InputButton::uppercase() const
{
    if (value >= 'a' && value <= 'z') return value - ('a' - 'A');
    return *this;
}

bool InputEvent::isValid() const { return key.value != KEY_NONE; }

bool InputEvent::isPressed() const { return static_cast<bool>(modifiers & MODIFIER_PRESSED); }

bool InputEvent::isRepeating() const { return static_cast<bool>(modifiers & MODIFIER_HELD); }

bool InputEvent::isUnicodeEvent() const { return is_unicode_point; }

FVec2 Input_t::getMousePosition() const { return mouse_position_last; }

bool Input_t::isButtonDown(InputButton button) const { return currently_held_buttons.count(button) > 0; }

FVec2 Input_t::getMouseDelta() const { return mouse_delta; }

float Input_t::getScrollDelta() const { return scroll_delta_last.y; }

InputEvent Input_t::wasButtonPressed(InputButton button) const
{
    for (const auto& evt : pending_events)
    {
        if (evt.isPressed() && evt.key == button && !evt.is_unicode_point) return evt;
    }
    return InputEvent{ KEY_NONE };
}

InputEvent Input_t::wasButtonReleased(InputButton button) const
{
    for (const auto& evt : pending_events)
    {
        if (!evt.isPressed() && !evt.isRepeating() && evt.key == button && !evt.is_unicode_point)
            return evt;
    }
    return InputEvent{ KEY_NONE };
}

Shortcut Input_t::createShortcut()
{
    Shortcut sc = std::shared_ptr<Shortcut_t>(new Shortcut_t(weak_self));
    allocated_shortcuts.push_back(sc);
    return sc;
}

InputEvent Input_t::getNextEvent()
{
    if (pending_events.empty()) return InputEvent{ KEY_NONE };
    InputEvent evt = pending_events.front();
    pending_events.pop_front();
    return evt;
}

void Input_t::clearQueue() { pending_events.clear(); }

Input Input_t::create(std::weak_ptr<Context_t> context)
{
    Input i      = std::shared_ptr<Input_t>(new Input_t(context));
    i->weak_self = i;
    return i;
}

Input_t::Input_t(std::weak_ptr<Context_t> context) { owner = context; }

void Input_t::submitEvent(InputEvent event) { pending_events.push_back(event); }

void Input_t::submitScroll(FVec2 scroll) { scroll_delta += scroll; }

void Input_t::update(FVec2 mouse_position)
{
    mouse_delta         = mouse_position - mouse_position_last;
    mouse_position_last = mouse_position;
    scroll_delta_last   = scroll_delta;
    scroll_delta        = FVec2{ 0.0f, 0.0f };

    for (const auto& evt : pending_events)
    {
        if (evt.is_unicode_point) continue;
        if (evt.isPressed() || evt.isRepeating()) currently_held_buttons.insert(evt.key);
        else
            currently_held_buttons.erase(evt.key);
    }

    for (auto it = pending_events.begin(); it != pending_events.end();)
    {
        bool consume = false;
        for (const auto& shortcut : allocated_shortcuts)
        {
            RGK_CHECK(shortcut.expired(),
                "rgk::Shortcut is invalid at check time, this should never happen")
            if (shortcut.lock()->check(*it))
            {
                consume = true;
                break;
            }
        }
        if (consume) it = pending_events.erase(it);
        else
            ++it;
    }

    owner.lock()->getMetrics()->counter(METRIC_COUNT_INPUTS_HANDLED, pending_events.size());
}
