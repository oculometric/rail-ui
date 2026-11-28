#include "widget.hpp"

using namespace rgk;

constexpr FVec2 chararacter_dimension_temp = { 8, 16 };

TransformDimension TransformDimension::toPixels(float parent_dim, float char_dim) const
{
    switch (units)
    {
    case UNIT_PIXELS:  return { value, UNIT_PIXELS };
    case UNIT_CHARS:   return { value * char_dim, UNIT_PIXELS };
    case UNIT_PERCENT: return { value * (parent_dim / 100.0f), UNIT_PIXELS };
    default:           RGK_CHECK(true, "invalid rgk::TransformUnit enum value")
    }
    return pixels(0);
}

TransformDimension TransformDimension::toChars(float parent_dim, float char_dim) const
{
    switch (units)
    {
    case UNIT_PIXELS:  return { value / char_dim, UNIT_CHARS };
    case UNIT_CHARS:   return { value, UNIT_CHARS };
    case UNIT_PERCENT: return { (value / char_dim) * (parent_dim / 100.0f), UNIT_CHARS };
    default:           RGK_CHECK(true, "invalid rgk::TransformUnit enum value")
    }
    return pixels(0);
}

TransformDimension TransformDimension::toPercent(float parent_dim, float char_dim) const
{
    switch (units)
    {
    case UNIT_PIXELS:  return { value / (parent_dim / 100.0f), UNIT_PERCENT };
    case UNIT_CHARS:   return { (value * char_dim) / (parent_dim / 100.0f), UNIT_PERCENT };
    case UNIT_PERCENT: return { value, UNIT_PERCENT };
    default:           RGK_CHECK(true, "invalid rgk::TransformUnit enum value")
    }
    return pixels(0);
}

TransformDimension TransformDimension::to(TransformUnit unit, float parent_dim, float char_dim) const
{
    switch (unit)
    {
    case UNIT_PIXELS:  return toPixels(parent_dim, char_dim);
    case UNIT_CHARS:   return toChars(parent_dim, char_dim);
    case UNIT_PERCENT: return toPercent(parent_dim, char_dim);
    default:           RGK_CHECK(true, "invalid rgk::TransformUnit enum value");
    }
    return pixels(0);
}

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

Transform::Transform(const Transform& other) { *this = other; }

const FVec2* Transform::getTransformPointer() const { return &calculated_offset; }

TransformArranger Transform::getArrangeMode() const { return transform_mode; }

void Transform::setArrangeMode(TransformArranger arrange_mode, bool preserve_calculated)
{
    if (arrange_mode == transform_mode) return;

    if (!preserve_calculated)
    {
        transform_mode = arrange_mode;
        return;
    }

    if (transform_mode == ARRANGER_POSITION_SIZE)
    {
        // calculate anchor/offset params based on calculated position and size
        const FVec2 parent_size = getParentSize();
        anchor_or_tl            = ANCHOR_TOP_LEFT;
        position_or_tl          = pixels(calculated_position);
        pivot_or_br             = ANCHOR_BOTTOM_RIGHT;
        size_or_br              = pixels(parent_size - (calculated_position + calculated_size));
    }
    else if (transform_mode == ARRANGER_ANCHOR_OFFSET)
    {
        // calculate position/size params based on calculated position and size
        anchor_or_tl   = ANCHOR_TOP_LEFT;
        position_or_tl = pixels(calculated_position);
        pivot_or_br    = ANCHOR_TOP_LEFT;
        size_or_br     = pixels(calculated_size);
    }
    else
    {
        RGK_CHECK(true, "invalid rgk::TransformArranger enum value")
    }

    transform_mode = arrange_mode;
}

TransformAnchor Transform::getAnchor() const { return anchor_or_tl; }

TransformAnchor Transform::getPivot() const
{
    switch (transform_mode)
    {
    case ARRANGER_POSITION_SIZE: return pivot_or_br;
    case ARRANGER_ANCHOR_OFFSET: return ANCHOR_TOP_LEFT;
    default:                     RGK_CHECK(true, "invalid rgk::TransformArranger enum value")
    }
    return ANCHOR_TOP_LEFT;
}

TVec2 Transform::getPosition() const
{
    switch (transform_mode)
    {
    case ARRANGER_POSITION_SIZE: return position_or_tl;
    case ARRANGER_ANCHOR_OFFSET: return pixels(calculated_position);
    default:                     RGK_CHECK(true, "invalid rgk::TransformArranger enum value")
    }
    return pixels(0, 0);
}

TVec2 Transform::getSize() const
{
    switch (transform_mode)
    {
    case ARRANGER_POSITION_SIZE: return size_or_br;
    case ARRANGER_ANCHOR_OFFSET: return pixels(calculated_size);
    default:                     RGK_CHECK(true, "invalid rgk::TransformArranger enum value")
    }
    return pixels(0, 0);
}

FVec2 Transform::getEvaluatedPosition() const { return evaluateDimension(getPosition()); }

FVec2 Transform::getEvaluatedSize() const { return evaluateDimension(getSize()); }

void Transform::setAnchor(TransformAnchor anchor)
{
    setArrangeMode(ARRANGER_POSITION_SIZE);
    if (anchor_or_tl == anchor) return;
    anchor_or_tl = anchor;
    arrange();
}

void Transform::setPivot(TransformAnchor pivot)
{
    setArrangeMode(ARRANGER_POSITION_SIZE);
    if (pivot_or_br == pivot) return;
    pivot_or_br = pivot;
    arrange();
}

void Transform::setPosition(TVec2 position)
{
    setArrangeMode(ARRANGER_POSITION_SIZE);
    if (evaluateDimension(position_or_tl) == evaluateDimension(position)) return;
    position_or_tl = position;
    arrange();
}

void Transform::setSize(TVec2 size)
{
    setArrangeMode(ARRANGER_POSITION_SIZE);
    if (evaluateDimension(size_or_br) == evaluateDimension(size)) return;
    size_or_br = size;
    arrange();
}

void Transform::translate(TVec2 offset)
{
    if (getArrangeMode() != ARRANGER_POSITION_SIZE) return;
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
    if (getArrangeMode() != ARRANGER_POSITION_SIZE) return;
    if ((factor.x - 1.0f) < 0.00001f && (factor.y - 1.0f) < 0.00001f) return;

    const FVec2 evaluated = evaluateDimension(size_or_br) * factor;
    size_or_br            = TVec2{
        reverseDimension(evaluated, size_or_br.x.units).x,
        reverseDimension(evaluated, size_or_br.y.units).y,
    };
    arrange();
}

void Transform::configure(TVec2 position, TVec2 size, TransformAnchor parent_anchor,
    TransformAnchor self_pivot)
{
    setArrangeMode(ARRANGER_POSITION_SIZE);
    position_or_tl = position;
    size_or_br     = size;
    anchor_or_tl   = parent_anchor;
    pivot_or_br    = self_pivot;
    arrange();
}

Transform Transform::make(TVec2 position, TVec2 size, TransformAnchor parent_anchor,
    TransformAnchor self_pivot)
{
    Transform t;
    t.configure(position, size, parent_anchor, self_pivot);
    return t;
}

std::pair<TransformAnchor, TVec2> Transform::getTopLeft() const { return { anchor_or_tl, position_or_tl }; }

std::pair<TransformAnchor, TVec2> Transform::getBottomRight() const { return { pivot_or_br, size_or_br }; }

void Transform::setTopLeft(TransformAnchor anchor, TVec2 offset)
{
    setArrangeMode(ARRANGER_ANCHOR_OFFSET);
    if (anchor_or_tl == anchor && evaluateDimension(position_or_tl) == evaluateDimension(offset)) return;
    anchor_or_tl   = anchor;
    position_or_tl = offset;
    arrange();
}

void Transform::setBottomRight(TransformAnchor anchor, TVec2 offset)
{
    setArrangeMode(ARRANGER_ANCHOR_OFFSET);
    if (pivot_or_br == anchor && evaluateDimension(size_or_br) == evaluateDimension(offset)) return;
    pivot_or_br = anchor;
    size_or_br  = offset;
    arrange();
}

void Transform::configure(TransformAnchor anchor_tl, TVec2 offset_tl, TransformAnchor anchor_br,
    TVec2 offset_br)
{
    setArrangeMode(ARRANGER_ANCHOR_OFFSET);
    anchor_or_tl   = anchor_tl;
    position_or_tl = offset_tl;
    pivot_or_br    = anchor_br;
    size_or_br     = offset_br;
    arrange();
}

Transform Transform::make(TransformAnchor anchor_tl, TVec2 offset_tl, TransformAnchor anchor_br,
    TVec2 offset_br)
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
    RGK_CHECK(index >= children.size(), "index out of bounds for rgk::Transform getChild")
    return children[index];
}

void Transform::setParent(Widget other)
{
    RGK_CHECK(other == getOwner(), "a rgk::Transform cannot be parented to itself")
    const bool is_context_invalid = other && (other->getContext() != getOwner()->getContext());
    RGK_CHECK(is_context_invalid, "a rgk::Transform cannot be parented to one from another rgk::Context")
    // if we have no owner (orphaned transform), we're not allowed to have a parent
    // if other is already our parent, do nothing
    // we cannot be our own parent
    // if other is valid, and belongs to a different context, abort (not allowed)
    if (!getOwner() || (other == getParent()) || (other == getOwner()) || is_context_invalid) return;

    if (getParent())
    {
// remove from current parent (clear var, remove from parent children)
#if !RGK_SAFETY_OFF
        bool found_self = false;
#endif
        for (auto it = getParent()->getTransform().children.begin();
            it != getParent()->getTransform().children.end(); ++it)
        {
            if ((*it) == getOwner())
            {
                getParent()->getTransform().children.erase(it);
#if !RGK_SAFETY_OFF
                found_self = true;
#endif
                break;
            }
        }
        RGK_CHECK(!found_self, "rgk::Transform could not find itself as a child of its parent")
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
    RGK_CHECK(!other, "a rgk::Transform cannot have a null child")
    RGK_CHECK(other == getOwner(), "a rgk::Transform cannot be parented to itself")
    const bool is_context_invalid = other && (other->getContext() != getOwner()->getContext());
    RGK_CHECK(is_context_invalid, "a rgk::Transform cannot be parented to one from another rgk::Context")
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
    if (transform_mode == ARRANGER_POSITION_SIZE)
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
    else if (transform_mode == ARRANGER_ANCHOR_OFFSET)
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

FVec2 rgk::Transform::getParentSize() const
{ return getParent() ? getParent()->getTransform().calculated_size : FVec2{ 100, 100 }; }

FVec2 Transform::evaluateDimension(TVec2 dimension) const
{
    const FVec2 parent_size = getParentSize();
    const FVec2 char_dim    = chararacter_dimension_temp;
    return { dimension.x.evaluate(parent_size.x, char_dim.x),
        dimension.y.evaluate(parent_size.y, char_dim.y) };
}

TVec2 Transform::reverseDimension(FVec2 dim_pixels, TransformUnit unit) const
{
    const FVec2 parent_size = getParentSize();
    const FVec2 char_dim    = chararacter_dimension_temp;
    TVec2 dim               = pixels(dim_pixels.x, dim_pixels.y);
    switch (unit)
    {
    case UNIT_PIXELS:
        return { dim.x.toPixels(parent_size.x, char_dim.x), dim.y.toPixels(parent_size.y, char_dim.y) };
    case UNIT_CHARS:
        return { dim.x.toChars(parent_size.x, char_dim.x), dim.y.toChars(parent_size.y, char_dim.y) };
    case UNIT_PERCENT:
        return { dim.x.toPercent(parent_size.x, char_dim.x), dim.y.toPercent(parent_size.y, char_dim.y) };
    default: RGK_CHECK(true, "invalid rgk::TransformUnit enum value")
    }
}

void Transform::takeOwnership(std::weak_ptr<Widget_t> new_owner)
{
    if (getOwner()) return;
    owner = new_owner;
}
