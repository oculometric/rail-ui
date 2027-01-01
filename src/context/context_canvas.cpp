#include "context.hpp"
#include "input.hpp"
#include "metrics.hpp"

using namespace rail;

static std::vector<Widget> getAllAffectedWidgets(Widget target, const std::vector<Widget>& all_widgets,
    const FVec2& mouse_position)
{
    // the first widget is offered the event

    // for each widget, the event is fired IF
    // - the mode is INPUT_MODE_CONSUME and event was offerred
    // - the mode is INPUT_MODE_SHARE_UPWARD and event was offerred
    // - the mode is INPUT_MODE_OBSERVE_CHILDREN

    // for each widget, the event will be offered up to its parent IF
    // - the mode is INPUT_MODE_IGNORE and event was offerred
    // - the mode is INPUT_MODE_SHARE_UPWARD and event was offerred

    // for any widget in the tree, the event is fired IF
    // - the mode is INPUT_MODE_IF_HOVERED and the mouse is inside the widget

    std::vector<Widget> to_fire;
    Widget current          = target;
    bool offered_to_current = true;
    bool fire_on_current    = false;
    bool offer_to_parent    = false;

    while (current)
    {
        switch (current->receivesInput())
        {
        case INPUT_MODE_IGNORE:
            if (offered_to_current) offer_to_parent = true;
            break;
        case INPUT_MODE_CONSUME:
            if (offered_to_current) { fire_on_current = true; }
            break;
        case INPUT_MODE_SHARE_UPWARD:
            if (offered_to_current)
            {
                fire_on_current = true;
                offer_to_parent = true;
            }
            break;
        case INPUT_MODE_OBSERVE_CHILDREN: fire_on_current = true; break;
        case INPUT_MODE_IF_HOVERED:       break;
        default:                          RAIL_NEVER(true, "invalid rail::WInputMode value")
        }

        if (fire_on_current) to_fire.push_back(current);
        current            = current->getParent();
        offered_to_current = offer_to_parent;
        offer_to_parent    = false;
        fire_on_current    = false;
    }

    for (const auto& w : all_widgets)
    {
        if (w->receivesInput() == INPUT_MODE_IF_HOVERED &&
            isPointInsideRect(mouse_position, *w->getTransform().getTransformPointer(),
                w->getTransform().getEvaluatedSize()))
        {
            to_fire.push_back(w);
        }
    }

    return to_fire;
}

void Context_t::doWidgetUpdate()
{
    metrics_manager->timer(METRIC_TIME_HEIRARCHY_PROCESSING, false);

    // make sure every widget actually has a parent, except the root
    for (auto widget : allocated_widgets)
    {
        if (widget.lock() != root_widget && !widget.lock()->getParent())
            widget.lock()->setParent(root_widget);
    }

    // find and queue up widgets in order by traversing the entire widget tree. these will be ordered so
    // that the last components are the deepest inside the tree (i.e. frontmost)
    std::vector<Widget> all_widgets;
    {
        size_t search_start = 0;
        if (root_widget->isEnabled()) all_widgets.push_back(root_widget);
        while (search_start < all_widgets.size())
        {
            Widget current = all_widgets[search_start];
            for (size_t child_index = 0; child_index < current->countChildren(); ++child_index)
            {
                if (current->getChild(child_index)->isEnabled())
                {
                    all_widgets.push_back(current->getChild(child_index));
                    RAIL_CHECK(current->getChild(child_index)->getParent() != current,
                        "invalid child-parent heirarchy identified during widget update")
                }
            }
            ++search_start;
        }
    }

    // ensure root widget transform state, in case someone fucked with it (parent, mode, position, size)
    root_widget->getTransform().setParent(nullptr);
    root_widget->getTransform().setPosition(pixels(0, 0));
    root_widget->getTransform().setSize(pixels(getSize()));
    root_widget->getTransform().setAnchor(ANCHOR_TOP_LEFT);
    root_widget->getTransform().setPivot(ANCHOR_TOP_LEFT);

    // do input, focus processing
    FVec2 mouse_pos   = getInput()->getMousePosition();
    FVec2 mouse_delta = getInput()->getMouseDelta();
    Widget now_under_cursor;
    // iterate backwards so that we always consider children before their parent, i.e. we hit the frontmost
    // widgets first
    for (auto it = all_widgets.rbegin(); it != all_widgets.rend(); ++it)
    {
        FVec2 rect_base = *(*it)->getTransform().getTransformPointer();
        FVec2 rect_size = (*it)->getTransform().getEvaluatedSize();
        if (isPointInsideRect(mouse_pos, rect_base, rect_size))
        {
            now_under_cursor = *it;
            break;
        }
    }

    // fire mouse enter/exit, update the cursor based on the hovered widget
    if (now_under_cursor != last_under_cursor.lock())
    {
        if (last_under_cursor.lock()) last_under_cursor.lock()->mouseExited();
        if (now_under_cursor)
        {
            now_under_cursor->mouseEntered();
            Widget target = now_under_cursor;
            while (target->getParent() && target->getDesiredCursor() == CURSOR_DONT_CARE)
                target = target->getParent();
            if (target->getDesiredCursor() == CURSOR_DONT_CARE) setCursor(CURSOR_NORMAL);
            else
                setCursor(now_under_cursor->getDesiredCursor());
        }
        else
            setCursor(CURSOR_BUSY);
    }

    auto widgets_to_fire_on = getAllAffectedWidgets(now_under_cursor, all_widgets, mouse_pos);

    // fire mouse drag/move
    bool is_a_mouse_down = false;
    for (IButtonValue b = MOUSE_LEFT; b <= MOUSE_8; b = static_cast<IButtonValue>(b + 1))
    {
        if (getInput()->isButtonDown(b))
        {
            is_a_mouse_down = true;
            for (const auto& w : widgets_to_fire_on) w->mouseDragged(mouse_delta, b);
        }
    }
    if (!is_a_mouse_down)
        for (const auto& w : widgets_to_fire_on) w->mouseMoved(mouse_delta);

    // fire mouse pressed/released/clicked
    for (IButtonValue b = MOUSE_LEFT; b <= MOUSE_8; b = static_cast<IButtonValue>(b + 1))
    {
        const FVec2 local_pos = now_under_cursor
                                    ? (mouse_pos - *now_under_cursor->getTransform().getTransformPointer())
                                    : FVec2{ 0, 0 };
        if (getInput()->wasButtonPressed(b).isValid())
        {
            mouse_down_positions[b - MOUSE_LEFT] = mouse_pos;
            mouse_down_widgets[b - MOUSE_LEFT]   = now_under_cursor;
            for (const auto& w : widgets_to_fire_on) w->mousePressed(b, local_pos);
        }
        if (getInput()->wasButtonReleased(b).isValid())
        {
            for (const auto& w : widgets_to_fire_on) w->mouseReleased(b, local_pos);
            if (mouse_down_widgets[b - MOUSE_LEFT].lock() == now_under_cursor)
            {
                for (const auto& w : widgets_to_fire_on) w->mouseClicked(b, local_pos);
            }
        }
    }

    last_under_cursor  = now_under_cursor;
    Widget list_base   = focused_widget.lock();
    widgets_to_fire_on = getAllAffectedWidgets(list_base, all_widgets, mouse_pos);

    // handle key and char events
    IEvent chr = getInput()->getNextEvent();
    while (chr.isValid())
    {
        if (chr.key.isMouseButton())
        {
            if (chr.isPressed()) makeFocus(now_under_cursor);
        }
        else
        {
            if (list_base != focused_widget.lock())
            {
                list_base          = focused_widget.lock();
                widgets_to_fire_on = getAllAffectedWidgets(list_base, all_widgets, mouse_pos);
            }

            // if it's a focus-advance event, then mabye consume it and skip to the next char event
            if (!chr.isUnicodeEvent() && (chr.isPressed() || chr.isRepeating()) && chr.key.value == KEY_TAB)
            {
                const bool consumed_by_widget =
                    list_base && list_base->isEnabled() && list_base->consumeFocusAdvance();
                if (!consumed_by_widget)
                {
                    if ((chr.modifiers & MODIFIER_ALL) == MODIFIER_NONE)
                    {
                        advanceFocus();
                        chr = getInput()->getNextEvent();
                        continue;
                    }
                    else if ((chr.modifiers & MODIFIER_ALL) == MODIFIER_SHIFT)
                    {
                        recedeFocus();
                        chr = getInput()->getNextEvent();
                        continue;
                    }
                }
            }

            if (chr.isUnicodeEvent())
            {
                for (const auto& w : widgets_to_fire_on)
                {
                    if (w->isEnabled()) w->charInput(static_cast<unsigned int>(chr.key.value));
                }
            }
            else
            {
                for (const auto& w : widgets_to_fire_on)
                {
                    if (!w->isEnabled()) continue;
                    if (chr.isPressed()) w->keyPressed(chr.key);
                    else if (chr.isRepeating())
                        w->keyRepeated(chr.key);
                    else
                        w->keyReleased(chr.key);
                }
            }
        }
        chr = getInput()->getNextEvent();
    }

    for (auto& widget : all_widgets) widget->doUpdate();

    for (auto& widget : all_widgets) widget->doRedraw();

    metrics_manager->timer(METRIC_TIME_HEIRARCHY_PROCESSING, true);
}

void Context_t::advanceFocus()
{
    Widget parent;
    Widget old_focus           = focused_widget.lock();
    Widget current             = old_focus;
    size_t child_index         = 0;
    bool search_start_visited  = false;
    const auto goToSearchStart = [&]()
    {
        search_start_visited = true;
        parent               = root_widget;
        child_index          = 0;
        if (child_index < parent->countChildren()) current = parent->getChild(child_index);
        else
            current = nullptr;
    };
    const auto findWidgetInParent = [&](Widget w)
    {
        parent  = w->getParent();
        current = w;
        for (child_index = 0; child_index < parent->countChildren(); ++child_index)
        {
            if (parent->getChild(child_index) == w) return;
        }
        RAIL_NEVER(true,
            "widget hierarchy invalid, child must always be present in its parent's child list")
    };
    const auto traverseToNext = [&]()
    {
        if (current->countChildren() > 0)
        {
            // if there are children we can step into, do that first and return
            child_index = 0;
            parent      = current;
            current     = parent->getChild(child_index);
            return;
        }
        while (child_index == parent->countChildren() - 1)
        {
            // while we are looking at the last sibling, climb to the parent
            if (!parent->getParent())
            {
                // the current parent is already top-level, so we can't step to its parent
                current = nullptr;
                return;
            }
            findWidgetInParent(parent);
        }
        // then go to the next sibling
        ++child_index;
        current = parent->getChild(child_index);
    };

    if (!current || !current->getParent())
    {
        // if there's no focus, or the focus has no parent start searching from the top of the tree
        goToSearchStart();
        // if there aren't any children of the search start (i.e. nothing to traverse to), return
        if (!current)
        {
            makeFocus(nullptr);
            return;
        }
    }
    else
    {
        // otherwise, find ourselves within the parent
        findWidgetInParent(current);
        // traverse to the next target
        traverseToNext();
    }

    // search for a focusable widget
    while (true)
    {
        // if the current widget is null (i.e. we ran out) traverse back to the top
        if (!current)
        {
            // if we've already seen the start, then there must be no available widgets
            if (search_start_visited)
            {
                makeFocus(old_focus);
                return;
            }
            else
            {
                goToSearchStart();
                continue;
            }
        }

        // if our conditions are satisfied, congrats we did it woohoo that was easy damn
        if (current && current->isFocusable() && current->isEnabled())
        {
            makeFocus(current);
            return;
        }

        // if the current widget is still the old focus, we've reached back to the beginning
        if (current == old_focus) return;

        // otherwise, just traverse to the next widget and try again in the next iteration
        Widget tmp = current;
        traverseToNext();
        // if the traversal resulted in us staying on the previous widget, return to prevent infinite loops
        if (tmp == current)
        {
            makeFocus(current);
            return;
        }
    }
}

void Context_t::recedeFocus()
{
    Widget parent;
    Widget old_focus              = focused_widget.lock();
    Widget current                = old_focus;
    size_t child_index            = 0;
    bool search_start_visited     = false;
    const auto stepToDeepestChild = [&]()
    {
        while (parent->countChildren() > 0) parent = parent->getChild(parent->countChildren() - 1);
        parent      = parent->getParent();
        child_index = parent->countChildren() - 1;
        current     = parent->getChild(child_index);
    };
    const auto goToSearchStart = [&]()
    {
        search_start_visited = true;
        // traverse to final widget in the heirarchy (pick final child at each level)
        parent = root_widget;
        if (parent->countChildren() == 0)
        {
            current = nullptr;
            return;
        }
        stepToDeepestChild();
    };
    const auto findWidgetInParent = [&](Widget w)
    {
        parent  = w->getParent();
        current = w;
        for (child_index = 0; child_index < parent->countChildren(); ++child_index)
        {
            if (parent->getChild(child_index) == w) return;
        }
        RAIL_NEVER(true,
            "widget hierarchy invalid, child must always be present in its parent's child list")
    };
    const auto traverseToNext = [&]()
    {
        if (child_index == 0)
        {
            // if there are no previous siblings to walk to, climb to the parent
            if (!parent->getParent())
            {
                // the current parent is already top-level, so we can't step to its parent
                current = nullptr;
                return;
            }
            findWidgetInParent(parent);
            return;
        }

        // otherwise step to the previous sibling
        --child_index;
        current = parent->getChild(child_index);

        while (current->countChildren() > 0)
        {
            // otherwise, step into the last child until we encounter one with no children of its own
            parent      = current;
            child_index = parent->countChildren() - 1;
            current     = parent->getChild(child_index);
        }
    };

    if (!current || !current->getParent())
    {
        // if there's no focus, or the focus has no parent start searching from the top of the tree
        goToSearchStart();
        // if there aren't any children of the search start (i.e. nothing to traverse to), return
        if (!current)
        {
            makeFocus(nullptr);
            return;
        }
    }
    else
    {
        // otherwise, find ourselves within the parent
        findWidgetInParent(current);
        // traverse to the next target
        traverseToNext();
    }

    // search for a focusable widget
    while (true)
    {
        // if the current widget is null (i.e. we ran out) traverse back to the top
        if (!current)
        {
            // if we've already seen the start, then there must be no available widgets
            if (search_start_visited)
            {
                makeFocus(old_focus);
                return;
            }
            else
            {
                goToSearchStart();
                continue;
            }
        }

        // if our conditions are satisfied, congrats we did it woohoo that was easy damn
        if (current && current->isFocusable() && current->isEnabled())
        {
            makeFocus(current);
            return;
        }

        // if the current widget is still the old focus, we've reached back to the beginning
        if (current == old_focus) return;

        // otherwise, just traverse to the next widget and try again in the next iteration
        Widget tmp = current;
        traverseToNext();
        // if the traversal resulted in us staying on the previous widget, return to prevent infinite loops
        if (tmp == current)
        {
            makeFocus(current);
            return;
        }
    }
}

void Context_t::makeFocus(Widget w)
{
    if (focused_widget.lock() == w) return;
    if (focused_widget.lock())
    {
        focused_widget.lock()->focused = false;
        focused_widget.lock()->focusedChanged();
    }
    if (w && !(w->isFocusable() && w->isEnabled())) w = nullptr;
    focused_widget = w;
    if (focused_widget.lock())
    {
        focused_widget.lock()->focused = true;
        focused_widget.lock()->focusedChanged();
    }
}

void Context_t::createWidgetInner(Widget widget)
{
    allocated_widgets.insert(widget);
    widget->finaliseInit(widget, weak_self);
    if (root_widget) widget->setParent(root_widget);
    widget->construct();
    widget->is_constructed = true;
}

Widget Context_t::findWidgetInner(const std::string& name) const
{
    for (const auto& w : allocated_widgets)
    {
        if (w.lock()->name == name) return w.lock();
    }
    return nullptr;
}
