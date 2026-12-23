#include "widget.hpp"

#include "context.hpp"
#include "input.hpp"

using namespace rail;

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
    RAIL_NEVER(true, "rail::Widget could not be found in owner's allocated list")
}

Context Widget_t::getContext() const { return owner.lock(); }

const Transform& Widget_t::getTransform() const { return transform; }

Transform& Widget_t::getTransform() { return transform; }

Widget Widget_t::getParent() const { return getTransform().getParent(); }

size_t Widget_t::countChildren() const { return getTransform().countChildren(); }

Widget Widget_t::getChild(size_t index) const { return getTransform().getChild(index); }

void Widget_t::setParent(Widget parent) { getTransform().setParent(parent); }

void Widget_t::removeFromHierarchy() { setParent(nullptr); }

void Widget_t::addChild(Widget child) { getTransform().addChild(child); }

bool Widget_t::isEnabled() const { return enabled == 0b11; }

void Widget_t::setEnabled(bool new_state)
{
    const bool old_enabled = isEnabled();
    if (new_state) enabled |= 0b01;
    else
        enabled &= ~0b01;
    const bool new_enabled = isEnabled();

    if (old_enabled != new_enabled)
    {
        if (is_constructed) enabledChanged();
        std::queue<Widget> update_queue;
        for (size_t child_index = 0; child_index < countChildren(); ++child_index)
            update_queue.push(getChild(child_index));

        while (!update_queue.empty())
        {
            Widget c = update_queue.front();
            update_queue.pop();
            const bool c_old_state      = c->isEnabled();
            const bool c_parent_enabled = c->getParent()->isEnabled();
            if (c_parent_enabled) c->enabled |= 0b10;
            else
                c->enabled &= ~0b10;
            const bool c_new_state = c->isEnabled();
            if (c_old_state != c_new_state)
            {
                if (c->is_constructed) c->enabledChanged();
                for (size_t child_index = 0; child_index < c->countChildren(); ++child_index)
                    update_queue.push(c->getChild(child_index));
            }
        }
    }
}

bool Widget_t::isFocused() const { return focused; }

void Widget_t::setName(const std::string& new_name) { name = new_name; }

void Widget_t::setName(const char* new_name, size_t name_size) { name = std::string(new_name, name_size); }

std::string Widget_t::getName() const { return name; }

void Widget_t::construct() {}

void Widget_t::doUpdate() {}

void Widget_t::doRedraw() {}

void Widget_t::mousePressed(IButton button, FVec2 local_position) {}

void Widget_t::mouseReleased(IButton button, FVec2 local_position) {}

void Widget_t::mouseClicked(IButton button, FVec2 local_position) {}

void Widget_t::mouseEntered() {}

void Widget_t::mouseExited() {}

void Widget_t::mouseMoved(FVec2 delta) {}

void Widget_t::mouseDragged(FVec2 delta, IButton button) {}

void Widget_t::scrollInput(FVec2 delta) {}

void Widget_t::keyPressed(IButton key) {}

void Widget_t::keyReleased(IButton key) {}

void Widget_t::keyRepeated(IButton key) {}

void Widget_t::charInput(unsigned int character) {}

void Widget_t::sizeChanged() {}

void Widget_t::enabledChanged() {}

void Widget_t::focusedChanged() {}

CCursor Widget_t::getDesiredCursor() { return CURSOR_DONT_CARE; }

bool Widget_t::isFocusable() { return false; }

bool Widget_t::consumeFocusAdvance() { return false; }

WInputMode Widget_t::receivesInput() { return INPUT_MODE_CONSUME; }

void Widget_t::applyParams(const std::vector<SConstructorArgument>& arguments) { return; }

const char* Widget_t::getTypeIDName() const { return "Widget"; }

size_t Widget_t::getArgumentIDCount() const { return 0; }

const char* Widget_t::getArgumentIDName(size_t index) const { return nullptr; }

void Widget_t::finaliseInit(std::weak_ptr<Widget_t> self, std::weak_ptr<Context_t> context)
{
    if (getContext()) return;
    weak_self = self;
    owner     = context;
    transform.takeOwnership(weak_self);
}
