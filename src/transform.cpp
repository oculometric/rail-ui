#include "component.hpp"

using namespace rgk;

constexpr FVec2 chararacter_dimension_temp = { 8, 16 };

TransformDimension TransformDimension::toPixels(float parent_dim, float char_dim) const
{
    switch (units)
    {
    default:
    case UNIT_PIXELS:  return { value, UNIT_PIXELS };
    case UNIT_CHARS:   return { value * char_dim, UNIT_PIXELS };
    case UNIT_PERCENT: return { value * (parent_dim / 100.0f), UNIT_PIXELS };
    }
}

TransformDimension TransformDimension::toChars(float parent_dim, float char_dim) const
{
    switch (units)
    {
    default:
    case UNIT_PIXELS:  return { value / char_dim, UNIT_CHARS };
    case UNIT_CHARS:   return { value, UNIT_CHARS };
    case UNIT_PERCENT: return { (value / char_dim) * (parent_dim / 100.0f), UNIT_CHARS };
    }
}

TransformDimension TransformDimension::toPercent(float parent_dim, float char_dim) const
{
    switch (units)
    {
    default:
    case UNIT_PIXELS:  return { value / (parent_dim / 100.0f), UNIT_PERCENT };
    case UNIT_CHARS:   return { (value * char_dim) / (parent_dim / 100.0f), UNIT_PERCENT };
    case UNIT_PERCENT: return { value, UNIT_PERCENT };
    }
}

const FVec2* Transform::getTransformPointer() const { return &calculated_offset; }

TransformMode Transform::getMode() const { return transform_mode; }

TransformAnchor Transform::getAnchor() const { return anchor_or_tl; }

TransformAnchor Transform::getPivot() const
{
    switch (transform_mode)
    {
    default:
    case TRANSFORM_POSITION_SIZE: return pivot_or_br;
    case TRANSFORM_ANCHOR_OFFSET: return ANCHOR_TOP_LEFT;
    }
}

TVec2 Transform::getPosition() const
{
    switch (transform_mode)
    {
    default:
    case TRANSFORM_POSITION_SIZE: return position_or_tl;
    case TRANSFORM_ANCHOR_OFFSET: return pixels(calculated_position);
    }
}

TVec2 Transform::getSize() const
{
    switch (transform_mode)
    {
    default:
    case TRANSFORM_POSITION_SIZE: return size_or_br;
    case TRANSFORM_ANCHOR_OFFSET: return pixels(calculated_size);
    }
}

void Transform::setAnchor(TransformAnchor anchor)
{
    setMode(TRANSFORM_POSITION_SIZE);
    anchor_or_tl = anchor;
    arrange();
}

void Transform::setPivot(TransformAnchor pivot)
{
    setMode(TRANSFORM_POSITION_SIZE);
    pivot_or_br = pivot;
    arrange();
}

void Transform::setPosition(TVec2 position)
{
    setMode(TRANSFORM_POSITION_SIZE);
    position_or_tl = position;
    arrange();
}

void Transform::setSize(TVec2 size)
{
    setMode(TRANSFORM_POSITION_SIZE);
    size_or_br = size;
    arrange();
}

std::pair<TransformAnchor, TVec2> Transform::getTopLeft() const { return { anchor_or_tl, position_or_tl }; }

std::pair<TransformAnchor, TVec2> Transform::getBottomRight() const { return { pivot_or_br, size_or_br }; }

void Transform::setTopLeft(TransformAnchor anchor, TVec2 offset)
{
    setMode(TRANSFORM_ANCHOR_OFFSET);
    anchor_or_tl   = anchor;
    position_or_tl = offset;
    arrange();
}

void Transform::setBottomRight(TransformAnchor anchor, TVec2 offset)
{
    setMode(TRANSFORM_ANCHOR_OFFSET);
    pivot_or_br = anchor;
    size_or_br  = offset;
    arrange();
}

void Transform::arrange()
{
    if (transform_mode == TRANSFORM_POSITION_SIZE)
    {
        calculated_size = evaluateDimension(size_or_br);
        calculated_position = evaluateDimension(position_or_tl);
        // TODO: offset position depending on (anchor, parent size) and (pivot, self size)
    }
    else if (transform_mode == TRANSFORM_ANCHOR_OFFSET)
    {

    }
    // TODO: arrange!
}

FVec2 Transform::evaluateDimension(TVec2 dimension) const
{
    FVec2 parent_size = { 100, 100 };
    if (parent) parent_size = parent->calculated_size;
    FVec2 char_dim = chararacter_dimension_temp;
    return { dimension.x.evaluate(parent_size.x, char_dim.x),
        dimension.y.evaluate(parent_size.y, char_dim.y) };
}

TVec2 Transform::reverseDimension(FVec2 dim_pixels, TransformUnit unit) const
{
    FVec2 parent_size = { 100, 100 };
    if (parent) parent_size = parent->calculated_size;
    FVec2 char_dim = chararacter_dimension_temp;

    TVec2 dim = pixels(dim_pixels.x, dim_pixels.y);
    switch (unit)
    {
    default:
    case UNIT_PIXELS:
        return { dim.x.toPixels(parent_size.x, char_dim.x), dim.y.toPixels(parent_size.y, char_dim.y) };
    case UNIT_CHARS:
        return { dim.x.toChars(parent_size.x, char_dim.x), dim.y.toChars(parent_size.y, char_dim.y) };
    case UNIT_PERCENT:
        return { dim.x.toPercent(parent_size.x, char_dim.x), dim.y.toPercent(parent_size.y, char_dim.y) };
    }
}