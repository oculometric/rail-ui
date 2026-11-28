#include "context.hpp"
#include "graphics.hpp"
#include "input.hpp"
#include "widget.hpp"

using namespace rgk;

///< @cond

void Button_t::construct()
{
    box = getContext()->getGraphics()->createPrimitive();
    box->setTransform(getTransform().getTransformPointer());
    box->position = { 0, 0 };
    box->size     = getTransform().getEvaluatedSize();
    makeSlicebox(box, getContext()->getGraphics()->getDefaultSliceAtlas(), 0);

    text = getContext()->getGraphics()->createPrimitive();
    text->setTransform(getTransform().getTransformPointer());
    text->position = { 0, (getTransform().getEvaluatedSize().y - 16.0f) / 2.0f };
    text->size     = getTransform().getEvaluatedSize();
    makeText(text, "Button", { 0, 0, 0, 1 },
        TextFormat{ .font_size = 16.0f, .align = ALIGN_CENTER, .flags = TEXT_FLAGS_BOLD },
        getContext()->getGraphics()->getDefaultFontAtlas());

    focuser = getContext()->getGraphics()->createPrimitive();
    focuser->setTransform(getTransform().getTransformPointer());
    focuser->position = { 4, 4 };
    focuser->size     = getTransform().getEvaluatedSize() - FVec2{ 8, 8 };
    focuser->setVisible(false);
    makeSlicebox(focuser, { 0.05f, 0.05f, 0.05f, 0.5f },
        getContext()->getGraphics()->getDefaultSliceAtlas(), 3);
}

void Button_t::mousePressed(InputButton button, FVec2 local_position)
{
    if (button == MOUSE_LEFT) makeSlicebox(box, getContext()->getGraphics()->getDefaultSliceAtlas(), 1);
}

void Button_t::mouseReleased(InputButton button, FVec2 local_position)
{
    if (button == MOUSE_LEFT) makeSlicebox(box, getContext()->getGraphics()->getDefaultSliceAtlas(), 0);
}

void Button_t::mouseEntered()
{
    if (getContext()->getInput()->isButtonDown(MOUSE_LEFT))
        makeSlicebox(box, getContext()->getGraphics()->getDefaultSliceAtlas(), 1);
}

void Button_t::mouseExited() { makeSlicebox(box, getContext()->getGraphics()->getDefaultSliceAtlas(), 0); }

void Button_t::keyPressed(InputButton key)
{
    if (key == KEY_ENTER || key == KEY_KP_ENTER || key == ' ')
        makeSlicebox(box, getContext()->getGraphics()->getDefaultSliceAtlas(), 1);
}

void Button_t::keyReleased(InputButton key)
{
    if (key == KEY_ENTER || key == KEY_KP_ENTER || key == ' ')
    {
        makeSlicebox(box, getContext()->getGraphics()->getDefaultSliceAtlas(), 0);
    }
}

void Button_t::doRedraw()
{
    box->commitOrdering();
    text->commitOrdering();
    focuser->commitOrdering();
}

void Button_t::sizeChanged()
{
    box->size      = getTransform().getEvaluatedSize();
    text->position = { 0, (getTransform().getEvaluatedSize().y - 16.0f) / 2.0f };
    text->size     = getTransform().getEvaluatedSize();
    focuser->size  = getTransform().getEvaluatedSize() - FVec2{ 8, 8 };
}

void Button_t::enabledChanged()
{
    box->setVisible(isEnabled());
    text->setVisible(isEnabled());
    focuser->setVisible(isEnabled() && isFocused());
}

void Button_t::focusedChanged() { focuser->setVisible(isEnabled() && isFocused()); }

CursorShape Button_t::getDesiredCursor() { return CURSOR_HAND; }

bool Button_t::isFocusable() { return true; }

///< @endcond
