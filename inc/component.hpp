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

    TransformDimension pixels(float parent_dim, float char_dim) const;
    TransformDimension chars(float parent_dim, float char_dim) const;
    TransformDimension percent(float parent_dim, float char_dim) const;
    float evaluate(float parent_dim, float char_dim) const { return pixels(parent_dim, char_dim).value; }
};

typedef Vec2<TransformDimension> TVec2;

constexpr TransformDimension pixels(float p) { return { UNIT_PIXELS, p }; }
constexpr TransformDimension chars(float c) { return { UNIT_CHARS, c }; }
constexpr TransformDimension percent(float p) { return { UNIT_PERCENT, p }; }

constexpr TVec2 pixels(float x, float y)
{
    return {
        { UNIT_PIXELS, x },
        { UNIT_PIXELS, y }
    };
}
constexpr TVec2 chars(float x, float y)
{
    return {
        { UNIT_CHARS, x },
        { UNIT_CHARS, y }
    };
}
constexpr TVec2 percent(float x, float y)
{
    return {
        { UNIT_PERCENT, x },
        { UNIT_PERCENT, y }
    };
}

struct Transform
{
private:
    TransformMode transform_mode = TRANSFORM_POSITION_SIZE;

    // used differently if in position-size mode or anchor-offset mode
    TransformAnchor anchor_or_tl = ANCHOR_TOP_LEFT;
    TransformAnchor pivot_or_br  = ANCHOR_TOP_LEFT;
    TVec2 position_or_tl         = pixels(0, 0);
    TVec2 size_or_br             = pixels(10, 10);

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
    void setMode(
        TransformMode mode); // TODO: convert between the two while preserving calculated position/size

    TransformAnchor getAnchor() const;
    TransformAnchor getPivot() const;
    TVec2 getPosition() const;
    TVec2 getSize() const;

    void setAnchor(TransformAnchor anchor);
    void setPivot(TransformAnchor pivot);
    void setPosition(TVec2 position);
    void setSize(TVec2 size);

    std::pair<TransformAnchor, TVec2> getTopLeft() const;
    std::pair<TransformAnchor, TVec2> getBottomRight() const;

    void setTopLeft(TransformAnchor anchor, TVec2 offset);
    void setBottomRight(TransformAnchor anchor, TVec2 offset);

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