#include "widget.hpp"

using namespace rail;

constexpr FVec2 chararacter_dimension_temp = { 8, 16 };

TAnchor rail::matchAnchorEnum(const std::string& str)
{
    if (str == "TOP_LEFT") return ANCHOR_TOP_LEFT;
    else if (str == "TOP_CENTER")
        return ANCHOR_TOP_CENTER;
    else if (str == "TOP_RIGHT")
        return ANCHOR_TOP_RIGHT;
    else if (str == "MIDDLE_LEFT")
        return ANCHOR_MIDDLE_LEFT;
    else if (str == "MIDDLE_CENTER")
        return ANCHOR_MIDDLE_CENTER;
    else if (str == "MIDDLE_RIGHT")
        return ANCHOR_MIDDLE_RIGHT;
    else if (str == "BOTTOM_LEFT")
        return ANCHOR_BOTTOM_LEFT;
    else if (str == "BOTTOM_CENTER")
        return ANCHOR_BOTTOM_CENTER;
    else if (str == "BOTTOM_RIGHT")
        return ANCHOR_BOTTOM_RIGHT;

    return static_cast<TAnchor>(-1);
}

TDimension TDimension::toPixels(float parent_dim, float char_dim) const
{
    switch (units)
    {
    case UNIT_PIXELS:  return { value, UNIT_PIXELS };
    case UNIT_CHARS:   return { value * char_dim, UNIT_PIXELS };
    case UNIT_PERCENT: return { value * (parent_dim / 100.0f), UNIT_PIXELS };
    default:           RAIL_CHECK(true, "invalid rail::TUnit enum value")
    }
    return pixels(0);
}

TDimension TDimension::toChars(float parent_dim, float char_dim) const
{
    switch (units)
    {
    case UNIT_PIXELS:  return { value / char_dim, UNIT_CHARS };
    case UNIT_CHARS:   return { value, UNIT_CHARS };
    case UNIT_PERCENT: return { (value / char_dim) * (parent_dim / 100.0f), UNIT_CHARS };
    default:           RAIL_CHECK(true, "invalid rail::TUnit enum value")
    }
    return pixels(0);
}

TDimension TDimension::toPercent(float parent_dim, float char_dim) const
{
    switch (units)
    {
    case UNIT_PIXELS:  return { value / (parent_dim / 100.0f), UNIT_PERCENT };
    case UNIT_CHARS:   return { (value * char_dim) / (parent_dim / 100.0f), UNIT_PERCENT };
    case UNIT_PERCENT: return { value, UNIT_PERCENT };
    default:           RAIL_CHECK(true, "invalid rail::TUnit enum value")
    }
    return pixels(0);
}

TDimension TDimension::to(TUnit unit, float parent_dim, float char_dim) const
{
    switch (unit)
    {
    case UNIT_PIXELS:  return toPixels(parent_dim, char_dim);
    case UNIT_CHARS:   return toChars(parent_dim, char_dim);
    case UNIT_PERCENT: return toPercent(parent_dim, char_dim);
    default:           RAIL_CHECK(true, "invalid rail::TUnit enum value")
    }
    return pixels(0);
}

///< @cond
Transform& Transform::operator=(const Transform& other)
{
    transform_mode = other.transform_mode;
    anchor_or_tl   = other.anchor_or_tl;
    pivot_or_br    = other.pivot_or_br;
    position_or_tl = other.position_or_tl;
    size_or_br     = other.size_or_br;

    if (getOwner()) arrange();
    else
    {
        calculated_offset   = other.calculated_offset;
        calculated_position = other.calculated_position;
        calculated_size     = other.calculated_size;
    }

    return *this;
}
///< @endcond

Transform::Transform(const Transform& other) { *this = other; }

const FVec2* Transform::getTransformPointer() const { return &calculated_offset; }

TLayout Transform::getLayoutMode() const { return transform_mode; }

void Transform::setLayoutMode(TLayout arrange_mode, bool preserve_calculated)
{
    if (arrange_mode == transform_mode) return;

    if (!preserve_calculated)
    {
        transform_mode = arrange_mode;
        return;
    }

    if (transform_mode == LAYOUT_POSITION_SIZE)
    {
        // calculate anchor/offset params based on calculated position and size
        const FVec2 parent_size = getParentSize();
        anchor_or_tl            = ANCHOR_TOP_LEFT;
        position_or_tl          = pixels(calculated_position);
        pivot_or_br             = ANCHOR_BOTTOM_RIGHT;
        size_or_br              = pixels(parent_size - (calculated_position + calculated_size));
    }
    else if (transform_mode == LAYOUT_ANCHOR_OFFSET)
    {
        // calculate position/size params based on calculated position and size
        anchor_or_tl   = ANCHOR_TOP_LEFT;
        position_or_tl = pixels(calculated_position);
        pivot_or_br    = ANCHOR_TOP_LEFT;
        size_or_br     = pixels(calculated_size);
    }
    else
    {
        RAIL_CHECK(true, "invalid rail::TLayout enum value")
    }

    transform_mode = arrange_mode;
}

TAnchor Transform::getAnchor() const { return anchor_or_tl; }

TAnchor Transform::getPivot() const
{
    switch (transform_mode)
    {
    case LAYOUT_POSITION_SIZE: return pivot_or_br;
    case LAYOUT_ANCHOR_OFFSET: return ANCHOR_TOP_LEFT;
    default:                   RAIL_CHECK(true, "invalid rail::TLayout enum value")
    }
    return ANCHOR_TOP_LEFT;
}

TVec2 Transform::getPosition() const
{
    switch (transform_mode)
    {
    case LAYOUT_POSITION_SIZE: return position_or_tl;
    case LAYOUT_ANCHOR_OFFSET: return pixels(calculated_position);
    default:                   RAIL_CHECK(true, "invalid rail::TLayout enum value")
    }
    return pixels(0, 0);
}

TVec2 Transform::getSize() const
{
    switch (transform_mode)
    {
    case LAYOUT_POSITION_SIZE: return size_or_br;
    case LAYOUT_ANCHOR_OFFSET: return pixels(calculated_size);
    default:                   RAIL_CHECK(true, "invalid rail::TLayout enum value")
    }
    return pixels(0, 0);
}

std::pair<TAnchor, TVec2> Transform::getTopLeft() const { return { anchor_or_tl, position_or_tl }; }

std::pair<TAnchor, TVec2> Transform::getBottomRight() const { return { pivot_or_br, size_or_br }; }

FVec2 Transform::getEvaluatedPosition() const { return calculated_position; }

FVec2 Transform::getEvaluatedSize() const { return calculated_size; }

void Transform::setAnchor(TAnchor anchor)
{
    setLayoutMode(LAYOUT_POSITION_SIZE);
    if (anchor_or_tl == anchor) return;
    anchor_or_tl = anchor;
    arrange();
}

void Transform::setPivot(TAnchor pivot)
{
    setLayoutMode(LAYOUT_POSITION_SIZE);
    if (pivot_or_br == pivot) return;
    pivot_or_br = pivot;
    arrange();
}

void Transform::setPosition(TVec2 position)
{
    setLayoutMode(LAYOUT_POSITION_SIZE);
    if (evaluateDimension(position_or_tl) == evaluateDimension(position)) return;
    position_or_tl = position;
    arrange();
}

void Transform::setSize(TVec2 size)
{
    setLayoutMode(LAYOUT_POSITION_SIZE);
    if (evaluateDimension(size_or_br) == evaluateDimension(size)) return;
    size_or_br = size;
    arrange();
}

void Transform::translate(TVec2 offset)
{
    if (getLayoutMode() != LAYOUT_POSITION_SIZE) return;
    if ((offset.x.value - 0.0f) < 0.00001f && (offset.y.value - 0.0f) < 0.00001f) return;

    const FVec2 evaluated = evaluateDimension(position_or_tl) + evaluateDimension(offset);
    position_or_tl        = TVec2{
        reverseDimension(evaluated, offset.x.units).x,
        reverseDimension(evaluated, offset.y.units).y,
    };
    arrange();
}

void Transform::scale(FVec2 factor)
{
    if (getLayoutMode() != LAYOUT_POSITION_SIZE) return;
    if ((factor.x - 1.0f) < 0.00001f && (factor.y - 1.0f) < 0.00001f) return;

    const FVec2 evaluated = evaluateDimension(size_or_br) * factor;
    size_or_br            = TVec2{
        reverseDimension(evaluated, size_or_br.x.units).x,
        reverseDimension(evaluated, size_or_br.y.units).y,
    };
    arrange();
}

void Transform::configure(TVec2 position, TVec2 size, TAnchor parent_anchor, TAnchor self_pivot)
{
    setLayoutMode(LAYOUT_POSITION_SIZE);
    position_or_tl = position;
    size_or_br     = size;
    anchor_or_tl   = parent_anchor;
    pivot_or_br    = self_pivot;
    arrange();
}

Transform Transform::make(TVec2 position, TVec2 size, TAnchor parent_anchor, TAnchor self_pivot)
{
    Transform t;
    t.configure(position, size, parent_anchor, self_pivot);
    return t;
}

void Transform::setTopLeft(TAnchor anchor, TVec2 offset)
{
    setLayoutMode(LAYOUT_ANCHOR_OFFSET);
    if (anchor_or_tl == anchor && evaluateDimension(position_or_tl) == evaluateDimension(offset)) return;
    anchor_or_tl   = anchor;
    position_or_tl = offset;
    arrange();
}

void Transform::setBottomRight(TAnchor anchor, TVec2 offset)
{
    setLayoutMode(LAYOUT_ANCHOR_OFFSET);
    if (pivot_or_br == anchor && evaluateDimension(size_or_br) == evaluateDimension(offset)) return;
    pivot_or_br = anchor;
    size_or_br  = offset;
    arrange();
}

void Transform::configure(TAnchor anchor_tl, TVec2 offset_tl, TAnchor anchor_br, TVec2 offset_br)
{
    setLayoutMode(LAYOUT_ANCHOR_OFFSET);
    anchor_or_tl   = anchor_tl;
    position_or_tl = offset_tl;
    pivot_or_br    = anchor_br;
    size_or_br     = offset_br;
    arrange();
}

Transform Transform::make(TAnchor anchor_tl, TVec2 offset_tl, TAnchor anchor_br, TVec2 offset_br)
{
    Transform t;
    t.configure(anchor_tl, offset_tl, anchor_br, offset_br);
    return t;
}

Widget Transform::getOwner() const { return owner.lock(); }

Widget Transform::getParent() const
{
    if (!getOwner()) return nullptr;
    return parent.lock();
}

size_t Transform::countChildren() const
{
    if (!getOwner()) return 0;
    return children.size();
}

Widget Transform::getChild(size_t index) const
{
    if (!getOwner()) return nullptr;
    RAIL_CHECK(index >= children.size(), "index out of bounds for rail::Transform getChild")
    return children[index];
}

void Transform::setParent(Widget other)
{
    RAIL_CHECK(other == getOwner(), "a rail::Transform cannot be parented to itself")
    const bool is_context_invalid = other && (other->getContext() != getOwner()->getContext());
    RAIL_CHECK(is_context_invalid, "a rail::Transform cannot be parented to one from another rail::Context")
    // if we have no owner (orphaned transform), we're not allowed to have a parent
    // if other is already our parent, do nothing
    // we cannot be our own parent
    // if other is valid, and belongs to a different context, abort (not allowed)
    if (!getOwner() || (other == getParent()) || (other == getOwner()) || is_context_invalid) return;

    if (getParent())
    {
// remove from current parent (clear var, remove from parent children)
#if !RAIL_SAFETY_OFF
        bool found_self = false;
#endif
        for (auto it = getParent()->getTransform().children.begin();
            it != getParent()->getTransform().children.end(); ++it)
        {
            if ((*it) == getOwner())
            {
                getParent()->getTransform().children.erase(it);
#if !RAIL_SAFETY_OFF
                found_self = true;
#endif
                break;
            }
        }
        RAIL_CHECK(!found_self, "rail::Transform could not find itself as a child of its parent")
        parent.reset();
    }

    if (other)
    {
        // add to new parent (set var, add to parent children)
        parent = other;
        getParent()->getTransform().children.push_back(getOwner());
    }

    arrange();
}

void Transform::addChild(Widget other)
{
    RAIL_CHECK(!other, "a rail::Transform cannot have a null child")
    RAIL_CHECK(other == getOwner(), "a rail::Transform cannot be parented to itself")
    const bool is_context_invalid = other && (other->getContext() != getOwner()->getContext());
    RAIL_CHECK(is_context_invalid, "a rail::Transform cannot be parented to one from another rail::Context")
    // if we have no owner (orphaned transform), we're not allowed to have children
    // we cannot have null children
    // we cannot be our own parent
    // if we are already the parent of other, do nothing
    // if other belongs to a different context, abort
    if (!getOwner() || !other || (other == getOwner()) ||
        (other->getTransform().getParent() == getOwner()) || is_context_invalid)
        return;
    other->getTransform().setParent(getOwner());
}

void Transform::arrange()
{
    const FVec2 parent_size = getParentSize();
    if (transform_mode == LAYOUT_POSITION_SIZE)
    {
        // basic position and size
        calculated_position = evaluateDimension(position_or_tl);
        calculated_size     = evaluateDimension(size_or_br);

        // anchor
        if (anchor_or_tl & 0b0011)
            calculated_position.x += parent_size.x * ((anchor_or_tl & 0b0010) ? 1.0f : 0.5f);
        if (anchor_or_tl & 0b1100)
            calculated_position.y += parent_size.y * ((anchor_or_tl & 0b1000) ? 1.0f : 0.5f);

        // pivot
        if (pivot_or_br & 0b0011)
            calculated_position.x -= calculated_size.x * ((pivot_or_br & 0b0010) ? 1.0f : 0.5f);
        if (pivot_or_br & 0b1100)
            calculated_position.y -= calculated_size.y * ((pivot_or_br & 0b1000) ? 1.0f : 0.5f);
    }
    else if (transform_mode == LAYOUT_ANCHOR_OFFSET)
    {
        // offsets into temporary variables (tl, br)
        calculated_position = evaluateDimension(position_or_tl);
        calculated_size     = -evaluateDimension(size_or_br);

        // top left anchor
        if (anchor_or_tl & 0b0011)
            calculated_position.x += parent_size.x * ((anchor_or_tl & 0b0010) ? 1.0f : 0.5f);
        if (anchor_or_tl & 0b1100)
            calculated_position.y += parent_size.y * ((anchor_or_tl & 0b1000) ? 1.0f : 0.5f);
        // bottom right anchor
        if (pivot_or_br & 0b0011)
            calculated_size.x += parent_size.x * ((pivot_or_br & 0b0010) ? 1.0f : 0.5f);
        if (pivot_or_br & 0b1100)
            calculated_size.y += parent_size.y * ((pivot_or_br & 0b1000) ? 1.0f : 0.5f);

        // normalise size
        calculated_size -= calculated_position;
    }

    // world-space offset
    calculated_offset =
        calculated_position + (getParent() ? getParent()->getTransform().calculated_offset : FVec2{ 0, 0 });

    for (auto child : children) child->getTransform().arrange();

    if ((calculated_size != previous_size) && getOwner() && getOwner()->is_constructed)
        getOwner()->sizeChanged();
    previous_size = calculated_size;
}

FVec2 rail::Transform::getParentSize() const
{ return getParent() ? getParent()->getTransform().calculated_size : FVec2{ 100, 100 }; }

FVec2 Transform::evaluateDimension(TVec2 dimension) const
{
    const FVec2 parent_size = getParentSize();
    const FVec2 char_dim    = chararacter_dimension_temp;
    return { dimension.x.evaluate(parent_size.x, char_dim.x),
        dimension.y.evaluate(parent_size.y, char_dim.y) };
}

TVec2 Transform::reverseDimension(FVec2 dim_pixels, TUnit unit) const
{
    const FVec2 parent_size = getParentSize();
    const FVec2 char_dim    = chararacter_dimension_temp;
    TVec2 dim               = pixels(dim_pixels.x, dim_pixels.y);
    return { dim.x.to(unit, parent_size.x, char_dim.x), dim.y.to(unit, parent_size.y, char_dim.y) };
}

void Transform::takeOwnership(std::weak_ptr<Widget_t> new_owner)
{
    if (getOwner()) return;
    owner = new_owner;
}
