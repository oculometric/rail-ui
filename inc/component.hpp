#pragma once

#include "vector.hpp"

#include <vector>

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

struct TransformDimension final
{
    float value;
    TransformUnit units;

    TransformDimension toPixels(float parent_dim, float char_dim) const;
    TransformDimension toChars(float parent_dim, float char_dim) const;
    TransformDimension toPercent(float parent_dim, float char_dim) const;
    float evaluate(float parent_dim, float char_dim) const { return toPixels(parent_dim, char_dim).value; }
};

constexpr TransformDimension pixels(float p) { return { p, UNIT_PIXELS }; }
constexpr TransformDimension chars(float c) { return { c, UNIT_CHARS }; }
constexpr TransformDimension percent(float p) { return { p, UNIT_PERCENT }; }

constexpr TVec2 pixels(float x, float y)
{
    return {
        { x, UNIT_PIXELS },
        { y, UNIT_PIXELS }
    };
}
constexpr TVec2 pixels(FVec2 v) { return pixels(v.x, v.y); }

constexpr TVec2 chars(float x, float y)
{
    return {
        { x, UNIT_CHARS },
        { y, UNIT_CHARS }
    };
}
constexpr TVec2 chars(FVec2 v) { return chars(v.x, v.y); }
constexpr TVec2 percent(float x, float y)
{
    return {
        { x, UNIT_PERCENT },
        { y, UNIT_PERCENT }
    };
}
constexpr TVec2 percent(FVec2 v) { return percent(v.x, v.y); }

struct Transform final
{
    friend class Widget_t;

private:
    TransformMode transform_mode = TRANSFORM_POSITION_SIZE;
    Widget_t* owner              = nullptr;
    Transform* parent            = nullptr;
    std::vector<Transform*> children;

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
    Transform()                                  = delete;
    Transform& operator=(const Transform& other) = delete;
    Transform(const Transform& other)            = delete;
    ~Transform()                                 = default;

    const FVec2* getTransformPointer() const;

    TransformMode getMode() const;
    // TODO: convert between the two while preserving calculated position/size
    void setMode(TransformMode mode, bool preserve_calculated = true);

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

private:
    Transform(Widget_t* owner); // TODO: only initialisable by the widget?

    // TODO: self-arrange (later if managed by parent owner, call parent owner arrange)
    void arrange();
    FVec2 evaluateDimension(TVec2 dimension) const;
    TVec2 reverseDimension(FVec2 dim_pixels, TransformUnit unit) const;

    // TODO: heirarchy parent-child (arrange self and children when modified)
    // TODO: owning widget (can provide custom arrange function!)
    // TODO: copyable/overwritable (i.e. params but without the parent stuff)
};

class Widget_t final
{
    // TODO: widget
};

} // namespace rgk
