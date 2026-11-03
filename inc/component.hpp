#pragma once

#include "vector.hpp"

namespace rgk
{

/**
 * lists out possible anchor/pivot positions relative to a bounding box (either the bounds of the parent or
 * the bounds of the self).
 *
 * TL - TC - TR
 * |    |    |
 * ML - MC - MR
 * |    |    |
 * BL - BC - BR
 */
enum Anchor : uint8_t
{
    TOP_LEFT,
    TOP_CENTER,
    TOP_RIGHT,
    MIDDLE_LEFT,
    MIDDLE_CENTER,
    MIDDLE_RIGHT,
    BOTTOM_LEFT,
    BOTTOM_CENTER,
    BOTTOM_RIGHT
};

struct Transform
{
private:
    bool position_size_mode = true;

    // used differently if in position-size mode or anchor-offset mode
    Anchor pivot_or_tl   = TOP_LEFT;
    Anchor anchor_or_br  = TOP_LEFT;
    FVec2 position_or_tl = { 0, 0 };
    FVec2 size_or_br     = { 0, 0 };

    // handed out when we query the 'post-arrange' values, calculated from the parent's position+size or
    // provided by the parent if using a custom arranger
    FVec2 calculated_offset;
    FVec2 calculated_position;
    FVec2 calculated_size;

public:
    Transform()  = default;
    ~Transform() = default;

    FVec2* getTransformPointer() const;

    bool isSimpleMode() const; // TODO: better names (an enum? ugh)
    void setSimpleMode(bool simple);

    Anchor getPivot() const;
    Anchor getAnchor() const;
    FVec2 getPosition() const;
    FVec2 getSize() const;

    void setPivot(Anchor pivot);
    void setAnchor(Anchor anchor);
    void setPosition(FVec2 position);
    void setSize(FVec2 size);

    std::pair<Anchor, FVec2> getTopLeft() const;
    std::pair<Anchor, FVec2> getBottomRight() const;

    void setTopLeft(Anchor anchor, FVec2 offset);
    void setBottomRight(Anchor anchor, FVec2 offset);

    void autoArrange(FVec2 parent_offset, FVec2 parent_size);
    void manualArrange(FVec2 calculated_offset, FVec2 calculated_size);

    // TODO: heirarchy parent-child?
    // TODO: all of these methods should behave sensibly regardless of which mode you're in
    // so getpivot should always be top-left in TLBR mode, getanchor should be anchor_or_tl, etc
    // and setting the TL in pos-size mode should preserve the rest (i.e. calculate the bottom anchor
    // accordingly to preserve existing size) and switch modes automatically
};

} // namespace rgk