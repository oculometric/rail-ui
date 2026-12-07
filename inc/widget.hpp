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
 * information is discarded in such cases. offers two different methods for positioning/sizing the transform
 * rect, see `ARRANGER_POSITION_SIZE` and `ARRANGER_ANCHOR_OFFSET` for more info.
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

    /**
     * @brief fetches a fixed pointer to the location of the world-space transform vector
     *
     * can be passed to `Primitive`s owned by `Widget`s. don't bother trying to modify it.
     *
     * @returns pointer to the calculated world-space transform
     */
    const FVec2* getTransformPointer() const;

    /**
     * @brief queries the current arrangement method in use
     *
     * @returns current arrange technique
     */
    TransformArranger getArrangeMode() const;
    /**
     * @brief updates the arrangement method, optionally preserving the current calculated dimensions
     *
     * @param arrange_mode new arrange technique
     * @param preserve_calculated if `true`, will attempt to preserve the calculated position and size
     */
    void setArrangeMode(TransformArranger arrange_mode, bool preserve_calculated = true);

    /**
     * @brief queries the parent anchor currently in use, if using `ARRANGER_POSITION_SIZE`
     *
     * may not give meaningful results if the transform is not currently using the position-size arrangement
     * technique. see `setAnchor` for more info.
     *
     * @returns current parent anchor
     */
    TransformAnchor getAnchor() const;
    /**
     * @brief queries the self pivot currently in use, if using `ARRANGER_POSITION_SIZE`
     *
     * may not give meaningful results if the transform is not currently using the position-size arrangement
     * technique. see `setAnchor` for more info.
     *
     * @returns current self pivot
     */
    TransformAnchor getPivot() const;
    /**
     * @brief queries the current position of the transform rect
     *
     * @returns desired position dimension, if using `ARRANGER_POSITION_SIZE`, otherwise the calculated
     * local position in pixels
     */
    TVec2 getPosition() const;
    /**
     * @brief queries the current size of the transform rect
     *
     * @returns desired size dimension, if using `ARRANGER_POSITION_SIZE`, otherwise the calculated size in
     * pixels
     */
    TVec2 getSize() const;
    /**
     * @brief queries the top-left anchor and offset currently in use, if using `ARRANGER_ANCHOR_OFFSET`
     *
     * may not give meaningful results if the transform is not currently using the anchor-offset arrangement
     * technique. see `setTopLeft` for more info.
     *
     * @returns pair containing the anchor and offset
     */
    std::pair<TransformAnchor, TVec2> getTopLeft() const;
    /**
     * @brief queries the bottom-right anchor and offset currently in use, if using `ARRANGER_ANCHOR_OFFSET`
     *
     * may not give meaningful results if the transform is not currently using the anchor-offset arrangement
     * technique. see `setBottomRight` for more info.
     *
     * @returns pair containing the anchor and offset
     */
    std::pair<TransformAnchor, TVec2> getBottomRight() const;

    /**
     * @brief queries the local physical position of the transform in pixels
     *
     * the value returned is in local space relative to the parent's top-left corner.
     *
     * @returns calculated local position in pixels
     */
    FVec2 getEvaluatedPosition() const;
    /**
     * @brief queries the physical size of the transform in pixels
     *
     * @returns calculated size in pixels
     */
    FVec2 getEvaluatedSize() const;

    /**
     * @brief updates the current parent anchor
     *
     * the anchor defines the point within the parent `Widget` which the position parameter is relative to.
     * so a transform with `position={0, 0}` and `anchor=ANCHOR_TOP_CENTER` will have its top-left corner
     * mapped to the top-center of the parent transform. this can be combined with the pivot parameter to
     * control widget positioning however you like.
     *
     * automatically switches to `ARRANGER_POSITION_SIZE` mode if this is not the current mode.
     *
     * @param anchor new parent anchor to apply
     */
    void setAnchor(TransformAnchor anchor);
    /**
     * @brief updates the current self pivot
     *
     * the pivot defines the point within the self `Widget` which the position parameter is relative to.
     * so a transform with `position={0, 0}` and `pivot=ANCHOR_TOP_CENTER` will have its top-center mapped
     * to the top-left corner of the parent transform. this can be combined with the anchor parameter to
     * control widget positioning however you like.
     *
     * automatically switches to `ARRANGER_POSITION_SIZE` mode if this is not the current mode.
     *
     * @param pivot new self pivot to apply
     */
    void setPivot(TransformAnchor pivot);
    /**
     * @brief updates the current position
     *
     * the position defines the offset between the parent anchor and the self pivot.
     *
     * automatically switches to `ARRANGER_POSITION_SIZE` mode if this is not the current mode.
     *
     * @param position new position to apply
     */
    void setPosition(TVec2 position);
    /**
     * @brief updates the current size
     *
     * the size defines the size of the transform rect, and is used to help position the rect for some pivot
     * modes.
     *
     * automatically switches to `ARRANGER_POSITION_SIZE` mode if this is not the current mode.
     *
     * @param size new size to apply
     */
    void setSize(TVec2 size);
    /**
     * @brief offsets the current position of the transform, only in `ARRANGER_POSITION_SIZE` mode
     *
     * the units of the internal and `offset` dimensions do not have to match.
     *
     * @param offset dimension to offset the position by
     */
    void translate(TVec2 offset);
    /**
     * @brief scales the current size of the transform, only in `ARRANGER_POSITION_SIZE` mode
     *
     * the units of the internal and `factor` dimensions do not have to match.
     *
     * @param factor dimension to scale the size by
     */
    void scale(FVec2 factor);
    /**
     * @brief configures all parameters of the transform for `ARRANGER_POSITION_SIZE` mode
     *
     * useful for configuring an entire transform in place, streamlining initialisation and avoiding
     * pointless math internally. sets the arrangement technique to position-size internally. see
     * `setPosition`, `setSize`, `setAnchor` and `setPivot` for more details on arrangement behaviour.
     *
     * @param position offset between the parent anchor and self pivot
     * @param size size of the transform rect
     * @param parent_anchor which part of the parent transform to anchor relative to
     * @param self_pivot which part of the self rect to anchor relative to
     */
    void configure(TVec2 position, TVec2 size, TransformAnchor parent_anchor = ANCHOR_TOP_LEFT,
        TransformAnchor self_pivot = ANCHOR_TOP_LEFT);
    /**
     * @brief configures all parameters of the transform for `ARRANGER_POSITION_SIZE` mode
     *
     * constructs a fully configured transform, streamlining initialisation and avoiding pointless math
     * internally. sets the arrangement technique to position-size internally. see `setPosition`, `setSize`,
     * `setAnchor` and `setPivot` for more details on arrangement behaviour.
     *
     * @param position offset between the parent anchor and self pivot
     * @param size size of the transform rect
     * @param parent_anchor which part of the parent transform to anchor relative to
     * @param self_pivot which part of the self rect to anchor relative to
     * @returns fully configured transform object
     */
    static Transform make(TVec2 position, TVec2 size, TransformAnchor parent_anchor = ANCHOR_TOP_LEFT,
        TransformAnchor self_pivot = ANCHOR_TOP_LEFT);

    /**
     * @brief updates the current top-left anchor and offset
     *
     * the anchor defines the point in the parent transform to anchor relative to, and the offset describes
     * the offset between it and the top-left of the self rect.
     *
     * automatically switches to `ARRANGER_ANCHOR_OFFSET` mode if this is not the current mode.
     *
     * @param anchor new anchor to apply
     * @param offset new offset to apply
     */
    void setTopLeft(TransformAnchor anchor, TVec2 offset);
    /**
     * @brief updates the current bottom-right anchor and offset
     *
     * the anchor defines the point in the parent transform to anchor relative to, and the offset describes
     * the offset between it and the bottom-right of the self rect.
     *
     * automatically switches to `ARRANGER_ANCHOR_OFFSET` mode if this is not the current mode.
     *
     * @param anchor new anchor to apply
     * @param offset new offset to apply
     */
    void setBottomRight(TransformAnchor anchor, TVec2 offset);
    /**
     * @brief configures all parameters of the transform for `ARRANGER_ANCHOR_OFFSET` mode
     *
     * useful for configuring an entire transform in place, streamlining initialisation and avoiding
     * pointless math internally. sets the arrangement technique to anchor-offset internally. see
     * `setTopLeft` and `setBottomRight` for more details on arrangement behaviour.
     *
     * @param anchor_tl parent anchor for the top-left corner
     * @param offset_tl offset from top-left anchor to top-left corner
     * @param anchor_br parent anchor for the bottom-right corner
     * @param offset_br offset from bottom-right anchor to bottom-right corner
     */
    void configure(TransformAnchor anchor_tl, TVec2 offset_tl, TransformAnchor anchor_br, TVec2 offset_br);
    /**
     * @brief configures all parameters of the transform for `ARRANGER_ANCHOR_OFFSET` mode
     *
     * constructs a fully configured transform, streamlining initialisation and avoiding pointless math
     * internally. sets the arrangement technique to anchor-offset internally. see `setTopLeft` and
     * `setBottomRight` for more details on arrangement behaviour.
     *
     * @param anchor_tl parent anchor for the top-left corner
     * @param offset_tl offset from top-left anchor to top-left corner
     * @param anchor_br parent anchor for the bottom-right corner
     * @param offset_br offset from bottom-right anchor to bottom-right corner
     * @returns fully configured transform object
     */
    static Transform make(TransformAnchor anchor_tl, TVec2 offset_tl, TransformAnchor anchor_br,
        TVec2 offset_br);

    /**
     * @brief retrieves the widget (if any) to which this transform belongs
     *
     * @returns owning widget, or `nullptr` if this is an orphaned transform
     */
    Widget getOwner() const;
    /**
     * @brief retrieves the parent widget above the owner
     *
     * @returns parent widget, or `nullptr` if this is an orphaned transform
     */
    Widget getParent() const;
    /**
     * @brief retrieves the number of children the owner has
     *
     * @returns number of children, or 0 if this is an orphaned transform
     */
    size_t countChildren() const;
    /**
     * @brief retrieves a child widget at a given index
     *
     * @param index index of the child to retrieve
     * @returns child widget, or `nullptr` if this is an orphaned transform or the specified index is out of
     * range
     */
    Widget getChild(size_t index) const;

    /**
     * @brief moves the owning `Widget` to be a child of the specified widget
     *
     * the owning widget will be removed from its existing parent, if there is one.
     *
     * does nothing under several possible conditions:
     * - `other` is already the parent of `owner`
     * - `other` is `owner`
     * - `other` belongs to a different context than `owner`
     * - `other` is an orphaned transform
     * - `owner` is an orphaned transform
     *
     * @param other desired parent widget, or `nullptr` to parent to the canvas root instead
     */
    void setParent(Widget other);
    /**
     * @brief adds a new widget as a child of our owner
     *
     * obeys the same rules for validity as `setParent`.
     *
     * @param other new child widget to adopt, `nullptr` is not allowed here
     */
    void addChild(Widget other);

private:
    /**
     * @brief executes position/size calculation logic
     *
     * derives the actual real physical size and parent-local and global-space positions of the rect which
     * the transform represents. also triggers children to be re-arranged as well.
     *
     * minimise calls to this where possible, as it may become computationally intensive.
     */
    void arrange();
    /**
     * @brief queries the parent's calculated size
     *
     * @returns parent's size in pixels, or a default size if there is no parent (or this is an orphaned
     * transform)
     */
    FVec2 getParentSize() const;
    /**
     * @brief evaluates a given dimension into pixels
     *
     * depends on the current parent size and character size being accurate, which we must assume they are.
     *
     * @param dimension 2D dimension vector in any unit format
     * @returns evaluated dimension in pixels
     */
    FVec2 evaluateDimension(TVec2 dimension) const;
    /**
     * @brief evaluates a given dimension in pixels into a different unit space
     *
     * depends on the current parent size and character size being accurate, which we must assume they are.
     *
     * @param dim_pixels dimension in pixels
     * @returns reconstructed 2D dimension vector in the given unit format
     */
    TVec2 reverseDimension(FVec2 dim_pixels, TransformUnit unit) const;

    /**
     * @brief allows a widget to take ownership of this transform during construction
     *
     * should only be called once, and only by a `Widget`.
     *
     * @param new_owner widget to which this transform will belong
     */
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

// TODO: ignore
//     - does not receive enter-exit events
//     - all other events sent to parent (recursive)
//     - if any parent in the heirarchy has hovered, it will receive it as well (recursive)

// TODO: consume
//     - receives all events
//     - enter-exit events are stopped
//     - if the direct parent has fromchildren, it will receive it as well (recursive)
//     - if any parent in the heirarchy has hovered, it will receive it as well (recursive)

// TODO: pass up
//     - receives all events
//     - enter-exit events are stopped
//     - parent receives it as well
//     - if 

// okay, so enter-exit events are only ever delivered

/**
 * @brief describes the fundamental unit of the UI hierarchy, a generic widget with no visuals or behaviour
 *
 * should always be handled via a smart pointer. must only be initialised via the `Context::createWidget`
 * method. this goes for all derived classes too! all meaningful `Widget` types derive from this class,
 * using the virtual methods to provide visuals, sound, input behaviour, etc. no `Widget_t` derived class is
 * allowed to use the constructor. bad things will happen.
 */
class Widget_t
{
    friend class Context_t;
    friend struct Transform;

private:
    std::weak_ptr<Widget_t> weak_self; ///< self reference so transforms/widgets can know who we are
    std::weak_ptr<Context_t> owner;    ///< overall context which owns this widget
    bool is_constructed = false;       ///< if `false` the widget is in an invalid/incomplete state
    Transform transform;               ///< manages position/size and hierarchy for us
    uint8_t enabled = 0b11;            ///< if the widget is visible and receives input events; first bit
                                       ///< means self enabled, second bit means parent enabled
    bool focused    = false;           ///< if `true`, the widget is currently focused by keyboard input

public:
    Widget_t& operator=(const Widget_t& other) = delete;
    Widget_t(const Widget_t& other)            = delete;
    virtual ~Widget_t();

    /**
     * @brief retrieves the UI context to which this widget belongs
     *
     * @returns owning UI context
     */
    Context getContext() const;
    /**
     * @brief retrieves the transform object describing the position/size of the widget
     *
     * @returns const reference to the transform
     */
    const Transform& getTransform() const;
    /**
     * @brief retrieves the transform object describing the position/size of the widget
     *
     * @returns reference to the transform
     */
    Transform& getTransform();

    /**
     * @brief retrieves the parent widget above this one
     *
     * utility function; calls `Transform::getParent` internally.
     *
     * @returns parent widget, or `nullptr` if there is none
     */
    Widget getParent() const;
    /**
     * @brief counts the child widgets below this one
     *
     * utility function; calls `Transform::countChildren` internally.
     *
     * @returns number of child widgets
     */
    size_t countChildren() const;
    /**
     * @brief retrieves a child widget at a given index
     *
     * utility function; calls `Transform::getChild` internally.
     *
     * @param index index of the child to retrieve
     * @returns child widget, or `nullptr` if the index was out of range
     */
    Widget getChild(size_t index) const;

    /**
     * @brief moves the widget to be a child of the specified parent
     *
     * utility function; calls `Transform::setParent` internally.
     *
     * @param parent new parent widget to be adopted by, or `nullptr` to free us from the hierarchy
     */
    void setParent(Widget parent);
    /**
     * @brief adds another widget as a child of the current widget
     *
     * utility function; calls `Transform::addChild` internally.
     *
     * @param child new widget to adopt
     */
    void addChild(Widget child);

    /**
     * @brief queries if the widget is currently enabled
     *
     * if the widget is not enabled, it is ignored for input/focus purposes, and is expected to make itself
     * invisible, kind of like a victorian child.
     *
     * @returns `true` if the widget is visible/active/enabled, or `false` if not
     */
    bool isEnabled() const;
    /**
     * @brief toggles the widget's enabled state
     *
     * disabling the widget means it is hidden and becomes inactive for input/focus. calls `enabledChanged`
     * if the value differs from the current state.
     *
     * @param new_state if `true` the widget will become enabled, otherwise it will become disabled
     */
    void setEnabled(bool new_state);
    /**
     * @brief queries if the widget currently has keyboard focus
     *
     * @returns `true` if the widget is currently focused and receiving keyboard events, otherwise `false`
     */
    bool isFocused() const;

protected:
    /**
     * @brief called to initialise the widget
     *
     * child classes must override this and do all of their initialisation here, such as creating
     * primitives.
     */
    virtual void construct();
    // TODO: void fromParams(...) {} // child classes construct from a bunch of arguments
    // TODO: virtual void fromNamedParams(std::map<std:string, type>) // used to mirror fromParams, but with
    // string names instead (for deserisation)

    /**
     * @brief called once per frame
     *
     * child classes may override this to run code on hierarchy tick, but be wary of performance cost and
     * whether it's actually needed (it probably isn't). execution order is top-down. this function runs
     * after input processing but before redrawing.
     */
    virtual void doUpdate();
    /**
     * @brief called to re-order graphics primitives
     *
     * child classes should override this to reorder its primitives by calling
     * `Primitive_t::commitOrdering`.
     */
    virtual void doRedraw();

    /**
     * @brief called when the mouse button starts being pressed down within the widget
     *
     * child classes may override this to handle mouse-down events.
     *
     * @param button mouse button for which the event is happening
     * @param local_position position within the widget where the event happened
     */
    virtual void mousePressed(InputButton button, FVec2 local_position);
    /**
     * @brief called when the mouse button stops being pressed down within the widget
     *
     * child classes may override this to handle mouse-up events.
     *
     * @param button mouse button for which the event is happening
     * @param local_position position within the widget where the event happened
     */
    virtual void mouseReleased(InputButton button, FVec2 local_position);
    /**
     * @brief called when the mouse button is clicked (down then up) within the widget
     *
     * child classes may override this to handle mouse-click events.
     *
     * @param button mouse button for which the event is happening
     * @param local_position position within the widget where the event happened
     */
    virtual void mouseClicked(InputButton button, FVec2 local_position);

    /**
     * @brief called when the mouse enters the widget rectangle
     *
     * child classes may override this to handle mouse-enter events.
     */
    virtual void mouseEntered();
    /**
     * @brief called when the mouse exits the widget rectangle
     *
     * child classes may override this to handle mouse-exit events.
     */
    virtual void mouseExited();
    /**
     * @brief called when the mouse moved within the widget rectangle
     *
     * child classes may override this to handle mouse-moved events.
     *
     * @param delta movement distance this frame in pixels
     */
    virtual void mouseMoved(FVec2 delta);
    /**
     * @brief called when the mouse moved while pressed down within the widget rectangle
     *
     * child classes may override this to handle mouse-dragged events.
     *
     * @param delta movement distance this frame in pixels
     * @param button mouse button currently held down
     */
    virtual void mouseDragged(FVec2 delta, InputButton button);
    /**
     * @brief called when scroll-wheel within the widget rectangle
     *
     * child classes may override this to handle scroll events.
     *
     * @param delta scroll distance this frame in meaningless units
     */
    virtual void scrollInput(FVec2 delta);

    /**
     * @brief called when a keyboard key starts being pressed down with the widget focused
     *
     * child classes may override this to handle key-down events. for accurate text input, `charInput`
     * should be used instead.
     *
     * @param key keyboard key for which the event is happening
     */
    virtual void keyPressed(InputButton key);
    /**
     * @brief called when a keyboard key stops being pressed down with the widget focused
     *
     * child classes may override this to handle key-up events. for accurate text input, `charInput`
     * should be used instead.
     *
     * @param key keyboard key for which the event is happening
     */
    virtual void keyReleased(InputButton key);
    /**
     * @brief called when a keyboard key is held down with the widget focused
     *
     * child classes may override this to handle key-repeat events. for accurate text input, `charInput`
     * should be used instead.
     *
     * @param key keyboard key for which the event is happening
     */
    virtual void keyRepeated(InputButton key);

    /**
     * @brief called when a text character is entered with the widget focused
     *
     * child classes may override this to handle text input events. text characters should be accurate to
     * the actual symbols being pressed on the keyboard.
     *
     * @param character unicode character point which was entered
     */
    virtual void charInput(unsigned int character);

    /**
     * @brief called when the size of the widget rectangle changes
     *
     * child classes may override this to modify primitives or other properties.
     */
    virtual void sizeChanged();
    /**
     * @brief called when the enabled state of the widget changes
     *
     * child classes should override this to hide their primitives.
     */
    virtual void enabledChanged();
    /**
     * @brief called when the widget gains or loses keyboard focus
     *
     * child classes may override this to change their appearance or play sounds.
     */
    virtual void focusedChanged();

    /**
     * @brief called to query the desired shape of the cursor when the mouse is inside the widget
     *
     * child classes may override this to request a specific cursor shape, including requesting different
     * shapes depending on where the cursor is within the widget.
     *
     * @returns desired cursor shape
     */
    virtual CursorShape getDesiredCursor();
    /**
     * @brief called to query if the widget is able to receive keyboard focus
     *
     * child classes may override this to specify whether they can be focused with the keyboard.
     *
     * @returns `true` if the widget should be focusable, or `false` if it should behave as a passive
     * element
     */
    virtual bool isFocusable();
    /**
     * @brief called to query if the widget will consume focus-advance input, such as pressing tab/shift+tab
     *
     * child classes may override this if they want to perform internal focus-advance behaviour, or receive
     * tab input events, such as multi-line text components.
     *
     * @returns `true` if the widget wants to handle the focus event itself, or `false` to allow the
     * `Context` to perform focus advance automatically
     */
    virtual bool consumeFocusAdvance();
    /**
     * @brief called to query the input handling behaviour for the widget
     *
     * child classes may override this to specify how and when they want to receive input events.
     *
     * @returns enum describing the input behaviour for the widget
     */
    virtual WidgetInputMode receivesInput();
    // TODO: arrange - preferred size, custom arrange

    /**
     * **child classes are not permitted to override/use/declare constructors!** base initialisation will be
     * incomplete at this stage. initialisation behaviour should instead be performed in the virtual
     * `construct` method.
     */
    Widget_t() = default;

private:
    /**
     * @brief internal function to finish setting up the widget
     *
     * assigns self pointer and context pointer from the `Context` which is creating us. this has to be
     * called by the owning context. the widget is not fully initialised until it has a self-pointer and an
     * owning context. you will cause fuckies if a widget somehow gets constructed without this being
     * called.
     *
     * @param self weak self pointer which can be passed to children, transform, etc
     * @param context UI context to which this widget belongs
     */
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
