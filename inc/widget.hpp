#pragma once

#include "vector.hpp"

#include <string>
#include <vector>

namespace rgk
{

/**
 * @addtogroup widget
 * @{
 */

/**
 * @brief enumerates possible anchor/pivot positions relative to a bounding box
 *
 * can specify anchoring relative to either the bounds of the parent or the bounds of the self.
 *
 * @code
 * TL - TC - TR
 * |    |    |
 * ML - MC - MR
 * |    |    |
 * BL - BC - BR
 * @endcode
 */
enum TransformAnchor : uint8_t
{
    ANCHOR_TOP_LEFT      = 0b0000, ///< top left anchor
    ANCHOR_TOP_CENTER    = 0b0001, ///< top center anchor
    ANCHOR_TOP_RIGHT     = 0b0010, ///< top right anchor
    ANCHOR_MIDDLE_LEFT   = 0b0100, ///< middle left anchor
    ANCHOR_MIDDLE_CENTER = 0b0101, ///< true center anchor
    ANCHOR_MIDDLE_RIGHT  = 0b0110, ///< middle right anchor
    ANCHOR_BOTTOM_LEFT   = 0b1000, ///< bottom left anchor
    ANCHOR_BOTTOM_CENTER = 0b1001, ///< bottom center anchor
    ANCHOR_BOTTOM_RIGHT  = 0b1010  ///< bottom right anchor
};

/**
 * @brief enumerates transform arrangement techniques
 */
enum TransformArranger : uint8_t
{
    ARRANGER_POSITION_SIZE, ///< specify a desired position and size for the transform, a choice of where in
                            ///< the parent the position should be relative to, and how the transform should
                            ///< be offset relative to its own size
    ARRANGER_ANCHOR_OFFSET  ///< specify a pair of offsets for the top-left and bottom-right corners of the
                            ///< transform, as well as anchors in the parent for where those offsets should
                            ///< be calculated relative to
};

/**
 * @brief enumerates possible unit values for transform sizes/positions/offsets
 */
enum TransformUnit : uint8_t
{
    UNIT_PIXELS, ///< measured in pixels (base value)
    UNIT_CHARS,  ///< measured in text character size (X, Y)
    UNIT_PERCENT ///< measured as a percentage of the parent's size (X, Y)
};

/**
 * @brief describes a measure of size/position/offset with a value and a unit scale
 */
struct TransformDimension final
{
    float value;         ///< dimension value
    TransformUnit units; ///< dimension unit

    /**
     * @brief converts the stored value to be measured in pixels
     *
     * @param parent_dim size of the parent in the relevant axis, for percentage units
     * @param char_dim size of text characters in the relevant axis, for character units
     * @returns new dimension measured in pixels, with the same physical size as the existing one
     */
    TransformDimension toPixels(float parent_dim, float char_dim) const;
    /**
     * @brief converts the stored value to be measured in text characters
     *
     * @param parent_dim size of the parent in the relevant axis, for percentage units
     * @param char_dim size of text characters in the relevant axis, for character units
     * @returns new dimension measured in characters, with the same physical size as the existing one
     */
    TransformDimension toChars(float parent_dim, float char_dim) const;
    /**
     * @brief converts the stored value to be measured in percentage of the parent
     *
     * @param parent_dim size of the parent in the relevant axis, for percentage units
     * @param char_dim size of text characters in the relevant axis, for character units
     * @returns new dimension measured in percent, with the same physical size as the existing one
     */
    TransformDimension toPercent(float parent_dim, float char_dim) const;
    /**
     * @brief converts the stored value to be measured in a different unit
     *
     * @param unit new unit type to convert to
     * @param parent_dim size of the parent in the relevant axis, for percentage units
     * @param char_dim size of text characters in the relevant axis, for character units
     * @returns new dimension measured in the desired units, with the same physical size as the existing one
     */
    TransformDimension to(TransformUnit unit, float parent_dim, float char_dim) const;
    /**
     * @brief evaluates the physical size of the dimension
     *
     * @param parent_dim size of the parent in the relevant axis, for percentage units
     * @param char_dim size of text characters in the relevant axis, for character units
     * @returns dimension size converted to pixels
     */
    float evaluate(float parent_dim, float char_dim) const { return toPixels(parent_dim, char_dim).value; }
};

///< @cond
constexpr TransformDimension pixels(float p) { return { p, UNIT_PIXELS }; }
constexpr TVec2 pixels(float x, float y) { return { pixels(x), pixels(y) }; }
constexpr TVec2 pixels(FVec2 v) { return pixels(v.x, v.y); }
constexpr TransformDimension chars(float c) { return { c, UNIT_CHARS }; }
constexpr TVec2 chars(float x, float y) { return { chars(x), chars(y) }; }
constexpr TVec2 chars(FVec2 v) { return chars(v.x, v.y); }
constexpr TransformDimension percent(float p) { return { p, UNIT_PERCENT }; }
constexpr TVec2 percent(float x, float y) { return { percent(x), percent(y) }; }
constexpr TVec2 percent(FVec2 v) { return percent(v.x, v.y); }
///< @endcond

/**
 * @brief handles positioning, sizing, and hierarchy management for `Widget`s
 *
 * can also be used outside widgets to transfer/store positioning and sizing information, but hierarchy
 * information is discarded in such cases.
 */
struct Transform final
{
    friend class Widget_t;

private:
    std::weak_ptr<Widget_t> owner;  ///< widget which owns this transform (optional)
    std::weak_ptr<Widget_t> parent; ///< parent widget of the owner widget
    std::vector<Widget> children;   ///< child widgets of the owner widget

    TransformArranger transform_mode = ARRANGER_POSITION_SIZE; ///< technique used for arranging

    TransformAnchor anchor_or_tl = ANCHOR_TOP_LEFT; ///< in P/S mode, point in the parent to anchor to;
                                                    ///< in A/O mode, parent anchor for top-left corner
    TransformAnchor pivot_or_br  = ANCHOR_TOP_LEFT; ///< in P/S mode, point in the self to pivot around;
                                                    ///< in A/O mode, parent anchor for bottom-right corner
    TVec2 position_or_tl         = pixels(0, 0);    ///< in P/S mode, offset between parent anchor and
                                                    ///< self pivot; in A/O mode, offset between
                                                    ///< top-left anchor of parent and top left rect corner
    TVec2 size_or_br             = pixels(10, 10);  ///< in P/S mode, size of transform; in A/O mode, offset
                                                    ///< between bottom-left anchor of parent and
                                                    ///< bottom-left rect corner

    FVec2 calculated_offset   = { 0, 0 }; ///< world-space calculated position in pixels (after arrange)
    FVec2 calculated_position = { 0, 0 }; ///< position-size mode equivalent of anchor-offset params
    FVec2 calculated_size     = { 0, 0 }; ///< position-size mode equivalent of anchor-offset params
    FVec2 previous_size       = { 0, 0 }; ///< last size of the transform for modification tracking

public:
    Transform() = default;
    ///< @cond
    Transform& operator=(const Transform& other);
    Transform(const Transform& other);
    ///< @endcond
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

/**
 * @brief enumerates input passing behaviour for widgets
 *
 * allows different types of widgets to specify how and when input should be sent to them, their parent, and
 * their children.
 */
enum WidgetInputMode
{
    INPUT_IGNORE,                ///< widget will not receive events, they will be sent to the parent
    INPUT_RECEIVE_AND_CONSUME,   ///< widget will receive events, and keep them to itself
    INPUT_RECEIVE_AND_PASS_UP,   ///< widget will receive events, but they will also be sent to the parent
    INPUT_RECEIVE_FROM_CHILDREN, ///< widget will always receive events from focused children
    INPUT_RECEIVE_IF_HOVERED,    ///< widget will always receive if the cursor is inside it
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

// TODO: clean up these widgets, move them somewhere more sensible

///< @cond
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
///< @endcond

/**@}*/

} // namespace rgk
