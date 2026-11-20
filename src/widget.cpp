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
}

Context Widget_t::getContext() const { return owner.lock(); }

const Transform& Widget_t::getTransform() const { return transform; }

Transform& Widget_t::getTransform() { return transform; }

bool Widget_t::isEnabled() const { return enabled; }

void Widget_t::setEnabled(bool new_state)
{
    if (enabled == new_state) return;
    enabled = new_state;
    enabledChanged();
}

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

void Widget_t::finaliseInit(std::weak_ptr<Widget_t> self, std::weak_ptr<Context_t> context)
{
    if (getContext()) return;
    weak_self = self;
    owner     = context;
    transform.takeOwnership(weak_self);
}