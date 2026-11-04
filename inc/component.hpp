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
enum TransformAnchor : uint8_t
{
    ANCHOR_TOP_LEFT      = 0b0000,
    ANCHOR_TOP_CENTER    = 0b0001,
    ANCHOR_TOP_RIGHT     = 0b0010,
    ANCHOR_MIDDLE_LEFT   = 0b0100,
    ANCHOR_MIDDLE_CENTER = 0b0101,
    ANCHOR_MIDDLE_RIGHT  = 0b0110,
    ANCHOR_BOTTOM_LEFT   = 0b1000,
    ANCHOR_BOTTOM_CENTER = 0b1001,
    ANCHOR_BOTTOM_RIGHT  = 0b1010
};

enum TransformMode : uint8_t
{
    TRANSFORM_POSITION_SIZE,
    TRANSFORM_ANCHOR_OFFSET
};

enum TransformUnit : uint8_t
{
    UNIT_PIXELS,
    UNIT_CHARS,
    UNIT_PERCENT
};

struct TransformDimension
{
    TransformUnit units;
    float value;
};

// TODO: dimensions???
typedef Vec2<TransformDimension> TVec2;

constexpr TransformDimension pixels(float p) { return { UNIT_PIXELS, p }; }
constexpr TransformDimension chars(float c) { return { UNIT_CHARS, c }; }
constexpr TransformDimension percent(float p) { return { UNIT_PERCENT, p }; }

struct Transform
{
private:
    TransformMode transform_mode = TRANSFORM_POSITION_SIZE;

    // used differently if in position-size mode or anchor-offset mode
    TransformAnchor anchor_or_tl  = ANCHOR_TOP_LEFT;
    TransformAnchor pivot_or_br   = ANCHOR_TOP_LEFT;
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

    const FVec2* getTransformPointer() const;

    TransformMode getMode() const;
    void setMode(TransformMode mode); // TODO: convert between the two while preserving calculated position/size

    TransformAnchor getAnchor() const;
    TransformAnchor getPivot() const;
    FVec2 getPosition() const;
    FVec2 getSize() const;

    void setAnchor(TransformAnchor anchor);
    void setPivot(TransformAnchor pivot);
    void setPosition(FVec2 position);
    void setSize(FVec2 size);

    std::pair<TransformAnchor, FVec2> getTopLeft() const;
    std::pair<TransformAnchor, FVec2> getBottomRight() const;

    void setTopLeft(TransformAnchor anchor, FVec2 offset);
    void setBottomRight(TransformAnchor anchor, FVec2 offset);

    void autoArrange(FVec2 parent_offset, FVec2 parent_size);
    void manualArrange(FVec2 calculated_offset, FVec2 calculated_size);

    // TODO: heirarchy parent-child?
    // TODO: all of these methods should behave sensibly regardless of which mode you're in
    // so getpivot should always be top-left in TLBR mode, getanchor should be anchor_or_tl, etc
    // and setting the TL in pos-size mode should preserve the rest (i.e. calculate the bottom anchor
    // accordingly to preserve existing size) and switch modes automatically
    // TODO: units????
};

} // namespace rgk