#include "input.hpp"

using namespace rgk;

Shortcut_t::~Shortcut_t()
{
    RGK_CHECK(owner.expired(), "rgk::Shortcut owner is invalid")
    for (auto it = owner.lock()->allocated_shortcuts.begin(); it != owner.lock()->allocated_shortcuts.end();
        ++it)
    {
        if (it->expired())
        {
            owner.lock()->allocated_shortcuts.erase(it);
            return;
        }
    }
    RGK_NEVER(true, "rgk::Shortcut could not be found in owner's allocated list")
}

void Shortcut_t::configure(InputButton trigger, InputModifier mods, std::function<void()> callback_func,
    std::function<bool()> condition)
{
    trigger_key       = trigger;
    trigger_mods      = mods & ~(InputModifier::MODIFIER_PRESSED | InputModifier::MODIFIER_HELD);
    callback          = callback_func;
    trigger_condition = condition;
}

void Shortcut_t::setTrigger(InputButton trigger, InputModifier mods)
{
    trigger_key  = trigger;
    trigger_mods = mods & ~(InputModifier::MODIFIER_PRESSED | InputModifier::MODIFIER_HELD);
}

void Shortcut_t::setCallback(std::function<void()> callback_func) { callback = callback_func; }

void Shortcut_t::setCondition(std::function<bool()> condition) { trigger_condition = condition; }

void Shortcut_t::fire(bool override_condition)
{
    if (callback && (override_condition || !trigger_condition || trigger_condition())) callback();
}

Shortcut_t::Shortcut_t(std::weak_ptr<Input_t> context) { owner = context; }

bool Shortcut_t::check(const InputEvent& event)
{
    if ((event.isPressed() || event.isRepeating()) &&
        ((event.modifiers & ~(InputModifier::MODIFIER_PRESSED | InputModifier::MODIFIER_HELD)) ==
            trigger_mods) &&
        (event.key == trigger_key) && !event.isUnicodeEvent())
    {
        fire(false);
        return true;
    }
    return false;
}
