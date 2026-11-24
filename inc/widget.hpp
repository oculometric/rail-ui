#pragma once

#include "vector.hpp"

#include <vector>
#include <string>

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

enum TransformArranger : uint8_t
{
    ARRANGER_POSITION_SIZE,
    ARRANGER_ANCHOR_OFFSET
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
    std::weak_ptr<Widget_t> owner;
    std::weak_ptr<Widget_t> parent;
    std::vector<Widget> children;

    TransformArranger transform_mode = ARRANGER_POSITION_SIZE;

    // used differently if in position-size mode or anchor-offset mode
    TransformAnchor anchor_or_tl = ANCHOR_TOP_LEFT;
    TransformAnchor pivot_or_br  = ANCHOR_TOP_LEFT;
    TVec2 position_or_tl         = pixels(0, 0);
    TVec2 size_or_br             = pixels(10, 10);

    // handed out when we query the 'post-arrange' values, calculated from the parent's position+size or
    // provided by the parent if using a custom arranger
    FVec2 calculated_offset   = { 0, 0 };
    FVec2 calculated_position = { 0, 0 };
    FVec2 calculated_size     = { 0, 0 };
    FVec2 previous_size       = { 0, 0 };

public:
    Transform() = default;
    Transform& operator=(const Transform& other);
    Transform(const Transform& other);
    ~Transform() = default;

    const FVec2* getTransformPointer() const;

    TransformArranger getArrangeMode() const;
    void setArrangeMode(TransformArranger arrange_mode, bool preserve_calculated = true);

    TransformAnchor getAnchor() const;
    TransformAnchor getPivot() const;
    TVec2 getPosition() const;
    TVec2 getSize() const;

    FVec2 getEvaluatedPosition() const;
    FVec2 getEvaluatedSize() const;

    void setAnchor(TransformAnchor anchor);
    void setPivot(TransformAnchor pivot);
    void setPosition(TVec2 position);
    void setSize(TVec2 size);
    void translate(TVec2 offset);
    void scale(FVec2 factor);
    void configure(TVec2 position, TVec2 size, TransformAnchor parent_anchor = ANCHOR_TOP_LEFT,
        TransformAnchor self_pivot = ANCHOR_TOP_LEFT);
    static Transform make(TVec2 position, TVec2 size, TransformAnchor parent_anchor = ANCHOR_TOP_LEFT,
        TransformAnchor self_pivot = ANCHOR_TOP_LEFT);

    std::pair<TransformAnchor, TVec2> getTopLeft() const;
    std::pair<TransformAnchor, TVec2> getBottomRight() const;

    void setTopLeft(TransformAnchor anchor, TVec2 offset);
    void setBottomRight(TransformAnchor anchor, TVec2 offset);
    void configure(TransformAnchor anchor_tl, TVec2 offset_tl, TransformAnchor anchor_br, TVec2 offset_br);
    static Transform make(TransformAnchor anchor_tl, TVec2 offset_tl, TransformAnchor anchor_br,
        TVec2 offset_br);

    Widget getOwner() const;
    Widget getParent() const;
    size_t countChildren() const;
    Widget getChild(size_t index) const;

    void setParent(Widget other);
    void addChild(Widget other);

private:
    void arrange();
    FVec2 getParentSize() const;
    FVec2 evaluateDimension(TVec2 dimension) const;
    TVec2 reverseDimension(FVec2 dim_pixels, TransformUnit unit) const;

    void takeOwnership(std::weak_ptr<Widget_t> new_owner);
};

enum WidgetInputMode
{
    INPUT_IGNORE,                // widget will not receive events, they will be sent to the parent
    INPUT_RECEIVE_AND_CONSUME,   // widget will receive events, and keep them to itself
    INPUT_RECEIVE_AND_PASS_UP,   // widget will receive events, but they will also be sent to the parent
    INPUT_RECEIVE_FROM_CHILDREN, // widget will always receive events from focused children
    INPUT_RECEIVE_IF_HOVERED,    // widget will always receive if the cursor is inside it
};

class Widget_t
{
    friend class Context_t;
    friend struct Transform;

private:
    std::weak_ptr<Widget_t> weak_self;
    std::weak_ptr<Context_t> owner;
    bool is_constructed = false;
    Transform transform;
    bool enabled = true;
    bool focused = false;

public:
    Widget_t& operator=(const Widget_t& other) = delete;
    Widget_t(const Widget_t& other)            = delete;
    virtual ~Widget_t();

    Context getContext() const;
    const Transform& getTransform() const;
    Transform& getTransform();

    Widget getParent() const;
    size_t countChildren() const;
    Widget getChild(size_t index) const;

    void setParent(Widget parent);
    void addChild(Widget child);

    bool isEnabled() const;
    void setEnabled(bool new_state);
    bool isFocused() const;

protected:
    // child classes use this to set up their primitives, etc
    virtual void construct();
    // TODO: void fromParams(...) {} // child classes construct from a bunch of arguments
    // TODO: virtual void fromNamedParams(std::map<std:string, type>) // used to mirror fromParams, but with
    // string names instead (for deserisation)

    virtual void doUpdate(); // basic update code runs here
    virtual void doRedraw(); // update primitives and ordering

    // mouse button started being pressed down inside this widget
    virtual void mousePressed(InputButton button, FVec2 local_position);
    // mouse button released inside this widget
    virtual void mouseReleased(InputButton button, FVec2 local_position);
    // mouse button pressed and released inside the widget (may have moved in between)
    virtual void mouseClicked(InputButton button, FVec2 local_position);

    virtual void mouseEntered();          // mouse cursor moved into the widget this frame
    virtual void mouseExited();           // mouse cursor moved out of the widget this frame
    virtual void mouseMoved(FVec2 delta); // mouse cursor moved this frame
    // mouse cursor moved while a button was down this frame
    virtual void mouseDragged(FVec2 delta, InputButton button);
    virtual void scrollInput(FVec2 delta);

    virtual void keyPressed(InputButton key);  // key started being pressed down with the widget focused
    virtual void keyReleased(InputButton key); // key stopped being pressed down with the widget focused
    virtual void keyRepeated(InputButton key); // key held/repeated with the widget focused

    virtual void charInput(unsigned int character); // character input fired (use for typing/text entry)

    virtual void sizeChanged();    // called when the transform's size changes
    virtual void enabledChanged(); // called when the widget's enabled state changes
    virtual void focusedChanged(); // widget became/lost the primary focus of the UI heirarchy

    virtual CursorShape getDesiredCursor();
    virtual bool isFocusable();
    virtual bool consumeFocusAdvance();
    virtual WidgetInputMode receivesInput();
    // TODO: arrange - preferred size, custom arrange

    // child classes are not allowed to use this! the context/self will not have been specified yet!
    Widget_t() = default;

private:
    // this has to be called by the owning context. the widget is not fully initialised until it has a
    // self-pointer and an owning context. you will cause fuckies if a widget gets constructed without this
    // being called
    void finaliseInit(std::weak_ptr<Widget_t> self, std::weak_ptr<Context_t> context);
};

typedef std::shared_ptr<class Label_t> Label;
class Label_t final : public Widget_t
{
private:
    Primitive text;

public:
    void setText(const std::string& str);

protected:
    void construct() override;
    void doRedraw() override;
    void sizeChanged() override;
    void enabledChanged() override;
};

typedef std::shared_ptr<class Button_t> Button;
class Button_t final : public Widget_t
{
private:
    Primitive box;
    Primitive text;
    Primitive focuser;

protected:
    void construct() override;
    void mousePressed(InputButton button, FVec2 local_position) override;
    void mouseReleased(InputButton button, FVec2 local_position) override;
    void mouseEntered() override;
    void mouseExited() override;
    void keyPressed(InputButton key) override;
    void keyReleased(InputButton key) override;
    void doRedraw() override;
    void sizeChanged() override;
    void enabledChanged() override;
    CursorShape getDesiredCursor() override;
    bool isFocusable() override;
    void focusedChanged() override;
};

} // namespace rgk
