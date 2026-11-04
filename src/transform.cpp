#include "component.hpp"

using namespace rgk;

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

FVec2 Transform::getPosition() const
{
    switch (transform_mode)
    {
    case TRANSFORM_POSITION_SIZE: return position_or_tl;
    case TRANSFORM_ANCHOR_OFFSET: return calculated_position;
    }
}

FVec2 Transform::getSize() const { return calculated_size; }

void Transform::setAnchor(TransformAnchor anchor)
{
    setMode(TRANSFORM_POSITION_SIZE);
    anchor_or_tl = anchor;
}

void Transform::setPivot(TransformAnchor pivot)
{
    setMode(TRANSFORM_POSITION_SIZE);
    pivot_or_br = pivot;
}

void Transform::setPosition(FVec2 position)
{
    setMode(TRANSFORM_POSITION_SIZE);
    position_or_tl = position;
}

void Transform::setSize(FVec2 size)
{
    setMode(TRANSFORM_POSITION_SIZE);
    size_or_br = size;
}

std::pair<TransformAnchor, FVec2> Transform::getTopLeft() const { return { anchor_or_tl, position_or_tl }; }

std::pair<TransformAnchor, FVec2> Transform::getBottomRight() const { return { pivot_or_br, size_or_br }; }

void Transform::setTopLeft(TransformAnchor anchor, FVec2 offset)
{
    setMode(TRANSFORM_ANCHOR_OFFSET);
    anchor_or_tl   = anchor;
    position_or_tl = offset;
}

void Transform::setBottomRight(TransformAnchor anchor, FVec2 offset)
{
    setMode(TRANSFORM_ANCHOR_OFFSET);
    pivot_or_br = anchor;
    size_or_br  = offset;
}
