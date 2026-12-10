#include "input.hpp"

using namespace rail;

IShortcut_t::~IShortcut_t()
{
    for (auto it = owner.lock()->allocated_shortcuts.begin(); it != owner.lock()->allocated_shortcuts.end();
        ++it)
    {
        if (it->expired())
        {
            owner.lock()->allocated_shortcuts.erase(it);
            return;
        }
    }
    RAIL_NEVER(true, "rail::IShortcut could not be found in owner's allocated list")
}

void IShortcut_t::configure(IButton trigger, IModifier mods, std::function<void()> callback_func,
    std::function<bool()> condition)
{
    trigger_key       = trigger.uppercase();
    trigger_mods      = mods & ~(IModifier::MODIFIER_PRESSED | IModifier::MODIFIER_HELD);
    callback          = callback_func;
    trigger_condition = condition;
}

void IShortcut_t::setTrigger(IButton trigger, IModifier mods)
{
    trigger_key  = trigger.uppercase();
    trigger_mods = mods & ~(IModifier::MODIFIER_PRESSED | IModifier::MODIFIER_HELD);
}

void IShortcut_t::setCallback(std::function<void()> callback_func) { callback = callback_func; }

void IShortcut_t::setCondition(std::function<bool()> condition) { trigger_condition = condition; }

void IShortcut_t::fire(bool override_condition)
{
    if (callback && (override_condition || !trigger_condition || trigger_condition())) callback();
}

IShortcut_t::IShortcut_t(std::weak_ptr<Input_t> context) { owner = context; }

bool IShortcut_t::check(const IEvent& event)
{
    if ((event.isPressed() || event.isRepeating()) &&
        ((event.modifiers & ~(IModifier::MODIFIER_PRESSED | IModifier::MODIFIER_HELD)) ==
            trigger_mods) &&
        (event.key == trigger_key) && !event.isUnicodeEvent())
    {
        fire(false);
        return true;
    }
    return false;
}
