#include "context.hpp"
#include "metrics.hpp"

using namespace rgk;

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
                    RGK_CHECK(current->getChild(child_index)->getParent() != current,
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

    // TODO: respect widget input handling preferences (WidgetInputMode)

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

    // fire mouse drag/move
    bool is_a_mouse_down = false;
    for (InputButtonValue b = MOUSE_LEFT; b <= MOUSE_8; b = static_cast<InputButtonValue>(b + 1))
    {
        if (getInput()->isButtonDown(b))
        {
            is_a_mouse_down = true;
            if (now_under_cursor) now_under_cursor->mouseDragged(mouse_delta, b);
        }
    }
    if (!is_a_mouse_down && now_under_cursor) now_under_cursor->mouseMoved(mouse_delta);

    // fire mouse pressed/released/clicked
    for (InputButtonValue b = MOUSE_LEFT; b <= MOUSE_8; b = static_cast<InputButtonValue>(b + 1))
    {
        const FVec2 local_pos = now_under_cursor
                                    ? (mouse_pos - *now_under_cursor->getTransform().getTransformPointer())
                                    : FVec2{ 0, 0 };
        if (getInput()->wasButtonPressed(b).isValid())
        {
            mouse_down_positions[b - MOUSE_LEFT] = mouse_pos;
            mouse_down_widgets[b - MOUSE_LEFT]   = now_under_cursor;
            if (now_under_cursor) now_under_cursor->mousePressed(b, local_pos);
        }
        if (getInput()->wasButtonReleased(b).isValid())
        {
            if (now_under_cursor) now_under_cursor->mouseReleased(b, local_pos);
            if (now_under_cursor && mouse_down_widgets[b - MOUSE_LEFT].lock() == now_under_cursor)
                now_under_cursor->mouseClicked(b, local_pos);
        }
    }

    last_under_cursor = now_under_cursor;

    // handle key and char events
    InputEvent chr = getInput()->getNextEvent();
    while (chr.isValid())
    {
        if (chr.key.isMouseButton())
        {
            if (chr.isPressed()) makeFocus(now_under_cursor);
        }
        else
        {
            if (chr.isUnicodeEvent() && focused_widget.lock() && focused_widget.lock()->isEnabled())
                focused_widget.lock()->charInput(static_cast<unsigned int>(chr.key.value));
            else
            {
                bool consumed_by_advance = false;
                if (chr.key.value == KEY_TAB && (chr.isPressed() || chr.isRepeating()))
                {
                    if (!focused_widget.lock() || !focused_widget.lock()->isEnabled() ||
                        !focused_widget.lock()->consumeFocusAdvance())
                    {
                        consumed_by_advance = true;
                        if (chr.modifiers & MODIFIER_SHIFT) recedeFocus();
                        else
                            advanceFocus();
                    }
                }

                if (!consumed_by_advance && focused_widget.lock() && focused_widget.lock()->isEnabled())
                {
                    if (chr.isPressed()) focused_widget.lock()->keyPressed(chr.key);
                    else if (chr.isRepeating())
                        focused_widget.lock()->keyRepeated(chr.key);
                    else
                        focused_widget.lock()->keyReleased(chr.key);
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
        parent      = root_widget;
        child_index = 0;
        if (child_index < parent->countChildren()) current = parent->getChild(child_index);
        else
            current = nullptr;
        search_start_visited = true;
    };
    const auto findWidgetInParent = [&](Widget w)
    {
        parent  = w->getParent();
        current = w;
        for (child_index = 0; child_index < parent->countChildren(); ++child_index)
        {
            if (parent->getChild(child_index) == w) return;
        }
        RGK_NEVER(true, "widget hierarchy invalid, child must always be present in its parent's child list")
    };
    const auto traverseToNext = [&]()
    {
        // TODO: complex logic goes here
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

        // // if we're looking at an invalid traversal target, traverse up to the parent
        // if (static_cast<size_t>(traversal_target) >= traversal_parent->countChildren())
        // {
        //     Widget last_parent = traversal_parent;
        //     traversal_parent   = last_parent->getParent();
        //     // if the current parent was already the highest level widget, traverse to the tree top
        //     if (!traversal_parent)
        //     {
        //         // if we've already looped back to the start, then we're in an infinite focus loop
        //         if (root_widget_zero_seen)
        //         {
        //             makeFocus(nullptr);
        //             return;
        //         }
        //         findSearchStart();
        //         continue;
        //     }
        //     // otherwise, find ourselves within the parent
        //     for (traversal_target = 0;
        //         static_cast<size_t>(traversal_target) < traversal_parent->countChildren();
        //         ++traversal_target)
        //     {
        //         if (traversal_parent->getChild(static_cast<size_t>(traversal_target)) == last_parent)
        //         break;
        //     }
        //     // and step to the next sibling
        //     ++traversal_target;
        //     continue;
        // }

        // Widget current = traversal_parent->getChild(static_cast<size_t>(traversal_target));
        // // if we've arrived at a focusable widget, we have found our target
        // if (current->isFocusable() && current->isEnabled())
        // {
        //     makeFocus(current);
        //     return;
        // }

        // // if there are children available, traverse into them
        // if (current->countChildren() > 0)
        // {
        //     traversal_parent = current;
        //     traversal_target = 0;
        //     continue;
        // }

        // // otherwise, traverse to the next sibling
        // ++traversal_target;
    }
}

void Context_t::recedeFocus()
{
    Widget traversal_parent;
    int32_t traversal_target;
    bool final_widget_max_seen = false;
    auto findSearchStart       = [&]()
    {
        // traverse to final widget in the heirarchy (pick final child at each level)
        traversal_parent = root_widget;
        while (traversal_parent->countChildren() > 0)
        {
            traversal_parent = traversal_parent->getChild(traversal_parent->countChildren() - 1);
        }
        traversal_parent      = traversal_parent->getParent();
        traversal_target      = static_cast<int32_t>(traversal_parent->countChildren()) - 1;
        final_widget_max_seen = true;
    };
    if (!focused_widget.lock() || !focused_widget.lock()->getParent())
    {
        // if there's no focus, or the focus has no parent start searching from the top of the tree
        findSearchStart();
    }
    else
    {
        // otherwise, find ourselves within the parent
        traversal_parent = focused_widget.lock()->getParent();
        for (traversal_target = 0;
            static_cast<size_t>(traversal_target) < traversal_parent->countChildren(); ++traversal_target)
        {
            if (traversal_parent->getChild(static_cast<size_t>(traversal_target)) == focused_widget.lock())
                break;
        }
        // and step to the previous sibling
        --traversal_target;
        // then traverse as far into that sibling as possible
        if (traversal_target > 0)
        {
            if (traversal_parent->getChild(static_cast<size_t>(traversal_target))->countChildren() > 0)
            {
                traversal_parent = traversal_parent->getChild(static_cast<size_t>(traversal_target));
                while (traversal_parent->countChildren() > 0)
                {
                    traversal_parent = traversal_parent->getChild(traversal_parent->countChildren() - 1);
                }
                traversal_parent = traversal_parent->getParent();
                traversal_target = static_cast<int32_t>(traversal_parent->countChildren()) - 1;
            }
        }
    }

    // search for a focusable widget
    while (true)
    {
        // if we're looking at an invalid traversal target, traverse up to the parent
        if (traversal_target < 0)
        {
            Widget last_parent = traversal_parent;
            traversal_parent   = last_parent->getParent();
            // if the current parent was already the highest level widget, traverse to the tree end
            if (!traversal_parent)
            {
                // if we've already looped back to the start, then we're in an infinite focus loop
                if (final_widget_max_seen)
                {
                    makeFocus(nullptr);
                    return;
                }
                findSearchStart();
                continue;
            }
            // otherwise, find ourselves within the parent
            for (traversal_target = 0;
                static_cast<size_t>(traversal_target) < traversal_parent->countChildren();
                ++traversal_target)
            {
                if (traversal_parent->getChild(static_cast<size_t>(traversal_target)) == last_parent) break;
            }
            // and step to the previous sibling
            --traversal_target;
            // then traverse as far into that sibling as possible
            if (traversal_target > 0)
            {
                if (traversal_parent->getChild(static_cast<size_t>(traversal_target))->countChildren() > 0)
                {
                    traversal_parent = traversal_parent->getChild(static_cast<size_t>(traversal_target));
                    while (traversal_parent->countChildren() > 0)
                    {
                        traversal_parent =
                            traversal_parent->getChild(traversal_parent->countChildren() - 1);
                    }
                    traversal_parent = traversal_parent->getParent();
                    traversal_target = static_cast<int32_t>(traversal_parent->countChildren()) - 1;
                }
            }
            continue;
        }

        Widget current = traversal_parent->getChild(static_cast<size_t>(traversal_target));
        // if we've arrived at a focusable widget, we have found our target
        if (current->isFocusable() && current->isEnabled())
        {
            makeFocus(current);
            return;
        }

        // otherwise, traverse to the next sibling
        --traversal_target;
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
