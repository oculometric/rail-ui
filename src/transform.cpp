#include "component.hpp"

using namespace rgk;

constexpr FVec2 chararacter_dimension_temp = { 8, 16 };

TransformDimension TransformDimension::pixels(float parent_dim, float char_dim) const
{
    switch (units)
    {
    case UNIT_PIXELS:  return { UNIT_PIXELS, value };
    case UNIT_CHARS:   return { UNIT_PIXELS, value * char_dim };
    case UNIT_PERCENT: return { UNIT_PIXELS, value * (parent_dim / 100.0f) };
    }
}

TransformDimension TransformDimension::chars(float parent_dim, float char_dim) const
{
    switch (units)
    {
    case UNIT_PIXELS:  return { UNIT_CHARS, value / char_dim };
    case UNIT_CHARS:   return { UNIT_CHARS, value };
    case UNIT_PERCENT: return { UNIT_CHARS, (value / char_dim) * (parent_dim / 100.0f) };
    }
}

TransformDimension TransformDimension::percent(float parent_dim, float char_dim) const
{
    switch (units)
    {
    case UNIT_PIXELS:  return { UNIT_PERCENT, value / (parent_dim / 100.0f) };
    case UNIT_CHARS:   return { UNIT_PERCENT, (value * char_dim) / (parent_dim / 100.0f) };
    case UNIT_PERCENT: return { UNIT_PERCENT, value };
    }
}

const FVec2* Transform::getTransformPointer() const { return &calculated_offset; }

TransformMode Transform::getMode() const { return transform_mode; }

TransformAnchor Transform::getAnchor() const { return anchor_or_tl; }

TransformAnchor Transform::getPivot() const
{
    switch (transform_mode)
    {
    case TRANSFORM_POSITION_SIZE: return pivot_or_br;
    case TRANSFORM_ANCHOR_OFFSET: return ANCHOR_TOP_LEFT;
    }
}

TVec2 Transform::getPosition() const
{
    switch (transform_mode)
    {
    case TRANSFORM_POSITION_SIZE: return position_or_tl;
    case TRANSFORM_ANCHOR_OFFSET: return pixels(calculated_position);
    }
}

TVec2 Transform::getSize() const
{
    switch (transform_mode)
    {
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
