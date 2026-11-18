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
    Widget_t* owner   = nullptr;
    Transform* parent = nullptr;
    std::vector<Transform*> children;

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
    Transform() = default;
    Transform& operator=(const Transform& other);
    Transform(const Transform& other);
    ~Transform() = default;

    const FVec2* getTransformPointer() const;

    TransformMode getMode() const;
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

    Transform* getParent() const;
    size_t countChildren() const;
    Transform* getChild(size_t index) const;

    void setParent(Transform* other); // TODO: you CANNOT parent to a widget in a different context! 
    void addChild(Transform* other);
    Widget getOwner() const; // TODO: switch from raw to weak ptr

private:
    void arrange();
    FVec2 evaluateDimension(TVec2 dimension) const;
    TVec2 reverseDimension(FVec2 dim_pixels, TransformUnit unit) const;

    void takeOwnership(Widget_t* new_owner);
};

class Widget_t
{
    friend class Context_t;

private:
    Transform transform;
    std::weak_ptr<Context_t> owner; // TODO: initialised by context

public:
    Widget_t& operator=(const Widget_t& other) = delete;
    Widget_t(const Widget_t& other)            = delete;
    virtual ~Widget_t()                        = default;

    Context getContext() const;
    Transform& getTransform() const;
    Transform& getTransform();

protected:
    virtual void construct() {} // child classes use this to set up their primitives, etc
    // TODO: void fromParams(...) {} // child classes construct from a bunch of arguments
    // TODO: virtual void fromNamedParams(std::map<std:string, type>) // used to mirror fromParams, but with
    // string names instead (for deserisation)

    virtual void doUpdate() {} // basic update code runs here
    virtual void doRedraw() {} // update primitives and ordering

    virtual void mousePressed(InputButton button, FVec2 local_position) {
    } // mouse button started being pressed down inside this widget
    virtual void mouseReleased(InputButton button, FVec2 local_position) {
    } // mouse button released inside this widget
    virtual void mouseClicked(InputButton button, FVec2 local_position) {
    } // mouse button pressed and released inside the widget (may have moved in between)

    virtual void mouseEntered() {}          // mouse cursor moved into the widget this frame
    virtual void mouseExited() {}           // mouse cursor moved out of the widget this frame
    virtual void mouseMoved(FVec2 delta) {} // mouse cursor moved this frame
    virtual void mouseDragged(FVec2 delta, InputButton button) {
    } // mouse cursor moved while a button was down this frame

    virtual void keyPressed(InputButton key) {}  // key started being pressed down with the widget focused
    virtual void keyReleased(InputButton key) {} // key stopped being pressed down with the widget focused
    virtual void keyRepeated(InputButton key) {} // key held/repeated with the widget focused

    virtual void charInput(unsigned int character) {} // character input fired (use for typing/text entry)

    // TODO: focus - isFocusable, capturesFocusAdvance, focus tree? receive inputs regardless of focus?
    // canvas focus depending on mouse position OR interaction OR tab?
    // TODO: cursors - wantsCursorChange, desiredCursor
    // TODO: arrange - preferred size, custom arrange

private:
    // TODO: heirarchy stuff, transform initialisation
    Widget_t(); // child classes are not allowed to use this for initialisation, the context will
                          // not have been specified yet!
};

} // namespace rgk
