#include "widget.hpp"

#include "context.hpp"
#include "input.hpp"

using namespace rgk;

Widget_t::~Widget_t()
{
    if (!owner.lock()) return;
    for (auto it = owner.lock()->allocated_widgets.begin(); it != owner.lock()->allocated_widgets.end();
        ++it)
    {
        if (it->expired())
        {
            owner.lock()->allocated_widgets.erase(it);
            return;
        }
    }
    RGK_NEVER(true, "rgk::Widget could not be found in owner's allocated list")
}

Context Widget_t::getContext() const { return owner.lock(); }

const Transform& Widget_t::getTransform() const { return transform; }

Transform& Widget_t::getTransform() { return transform; }

Widget Widget_t::getParent() const { return getTransform().getParent(); }

size_t Widget_t::countChildren() const { return getTransform().countChildren(); }

Widget Widget_t::getChild(size_t index) const { return getTransform().getChild(index); }

void Widget_t::setParent(Widget parent) { getTransform().setParent(parent); }

void Widget_t::addChild(Widget child) { getTransform().addChild(child); }

bool Widget_t::isEnabled() const { return enabled; }

void Widget_t::setEnabled(bool new_state)
{
    if (enabled == new_state) return;
    enabled = new_state;
    if (is_constructed) enabledChanged();
}

bool Widget_t::isFocused() const { return focused; }

void Widget_t::construct() {}

void Widget_t::doUpdate() {}

void Widget_t::doRedraw() {}

void Widget_t::mousePressed(InputButton button, FVec2 local_position) {}

void Widget_t::mouseReleased(InputButton button, FVec2 local_position) {}

void Widget_t::mouseClicked(InputButton button, FVec2 local_position) {}

void Widget_t::mouseEntered() {}

void Widget_t::mouseExited() {}

void Widget_t::mouseMoved(FVec2 delta) {}

void Widget_t::mouseDragged(FVec2 delta, InputButton button) {}

void Widget_t::scrollInput(FVec2 delta) {}

void Widget_t::keyPressed(InputButton key) {}

void Widget_t::keyReleased(InputButton key) {}

void Widget_t::keyRepeated(InputButton key) {}

void Widget_t::charInput(unsigned int character) {}

void Widget_t::sizeChanged() {}

void Widget_t::enabledChanged() {}

void Widget_t::focusedChanged() {}

CursorShape Widget_t::getDesiredCursor() { return CURSOR_DONT_CARE; }

bool Widget_t::isFocusable() { return false; }

bool Widget_t::consumeFocusAdvance() { return false; }

WidgetInputMode Widget_t::receivesInput() { return INPUT_RECEIVE_AND_CONSUME; }

void Widget_t::finaliseInit(std::weak_ptr<Widget_t> self, std::weak_ptr<Context_t> context)
{
    if (getContext()) return;
    weak_self = self;
    owner     = context;
    transform.takeOwnership(weak_self);
}
