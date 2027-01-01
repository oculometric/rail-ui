#include "input.hpp"

#include "context.hpp"
#include "metrics.hpp"

using namespace rail;

bool IButton::isTextKey() const { return value >= '!' && value <= '~'; }

bool IButton::isMouseButton() const { return value >= MOUSE_LEFT && value <= MOUSE_8; }

IButton IButton::uppercase() const
{
    if (value >= 'a' && value <= 'z') return value - ('a' - 'A');
    return *this;
}

bool IEvent::isValid() const { return key.value != KEY_NONE; }

bool IEvent::isPressed() const { return static_cast<bool>(modifiers & MODIFIER_PRESSED); }

bool IEvent::isRepeating() const { return static_cast<bool>(modifiers & MODIFIER_HELD); }

bool IEvent::isUnicodeEvent() const { return is_unicode_point; }

FVec2 Input_t::getMousePosition() const
{
#if RAIL_ENABLE_INPUT
    return mouse_position_last;
#else
    return FVec2{ 0, 0 };
#endif
}

bool Input_t::isButtonDown(IButton button) const
{
#if RAIL_ENABLE_INPUT
    return currently_held_buttons.count(button) > 0;
#else
    return false;
#endif
}

FVec2 Input_t::getMouseDelta() const
{
#if RAIL_ENABLE_INPUT
    return mouse_delta;
#else
    return FVec2{ 0, 0 };
#endif
}

float Input_t::getScrollDelta() const
{
#if RAIL_ENABLE_INPUT
    return scroll_delta_last.y;
#else
    return 0.0f;
#endif
}

IEvent Input_t::wasButtonPressed(IButton button) const
{
#if RAIL_ENABLE_INPUT
    for (const auto& evt : pending_events)
    {
        if (evt.isPressed() && evt.key == button && !evt.is_unicode_point) return evt;
    }
#endif
    return IEvent{ KEY_NONE };
}

IEvent Input_t::wasButtonReleased(IButton button) const
{
#if RAIL_ENABLE_INPUT
    for (const auto& evt : pending_events)
    {
        if (!evt.isPressed() && !evt.isRepeating() && evt.key == button && !evt.is_unicode_point)
            return evt;
    }
#endif
    return IEvent{ KEY_NONE };
}

IShortcut Input_t::createShortcut()
{
#if RAIL_ENABLE_INPUT
    IShortcut sc = std::shared_ptr<IShortcut_t>(new IShortcut_t(weak_self));
    allocated_shortcuts.push_back(sc);
    return sc;
#else
    return nullptr;
#endif
}

IEvent Input_t::getNextEvent()
{
#if RAIL_ENABLE_INPUT
    if (pending_events.empty()) return IEvent{ KEY_NONE };
    IEvent evt = pending_events.front();
    pending_events.pop_front();
    return evt;
#else
    return IEvent{ KEY_NONE };
#endif
}

void Input_t::clearQueue()
{
#if RAIL_ENABLE_INPUT
    pending_events.clear();
#endif
}

Input Input_t::create(std::weak_ptr<Context_t> context)
{
    Input i = std::shared_ptr<Input_t>(new Input_t(context));
#if RAIL_ENABLE_INPUT
    i->weak_self = i;
#endif
    return i;
}

Input_t::Input_t(std::weak_ptr<Context_t> context)
{
#if RAIL_ENABLE_INPUT
    owner = context;
#endif
}

void Input_t::submitEvent(IEvent event)
{
#if RAIL_ENABLE_INPUT
    pending_events.push_back(event);
#endif
}

void Input_t::submitScroll(FVec2 scroll)
{
#if RAIL_ENABLE_INPUT
    scroll_delta += scroll;
#endif
}

void Input_t::update(FVec2 mouse_position)
{
#if RAIL_ENABLE_INPUT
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
            RAIL_NEVER(shortcut.expired(),
                "rail::IShortcut is invalid at check time, this should never happen")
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
#endif
}
