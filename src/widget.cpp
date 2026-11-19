#include "widget.hpp"

using namespace rgk;

Context Widget_t::getContext() const { return owner.lock(); }

const Transform& Widget_t::getTransform() const { return transform; }

Transform& Widget_t::getTransform() { return transform; }

void Widget_t::finaliseInit(std::weak_ptr<Widget_t> self, std::weak_ptr<Context_t> context)
{
    if (getContext()) return;
    weak_self = self;
    owner     = context;
    transform.takeOwnership(weak_self);
}