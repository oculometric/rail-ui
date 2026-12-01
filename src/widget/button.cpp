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
    box->setRect({ 0, 0 }, getTransform().getEvaluatedSize());
    box->makeSlicebox(BORDERS_ALL, { getContext()->getGraphics()->getDefaultSliceAtlas(), 0 });

    text = getContext()->getGraphics()->createPrimitive();
    text->setTransform(getTransform().getTransformPointer());
    text->setRect({ 0, (getTransform().getEvaluatedSize().y - 16.0f) / 2.0f },
        getTransform().getEvaluatedSize());
    text->makeText({ 0, 0, 0, 1 }, { 0, 0, 0, 0 }, "Button",
        TextFormat{ .font_size = 16.0f, .align = ALIGN_CENTER, .flags = TEXT_FLAGS_BOLD },
        getContext()->getGraphics()->getDefaultFontAtlas());

    focuser = getContext()->getGraphics()->createPrimitive();
    focuser->setTransform(getTransform().getTransformPointer());
    focuser->setRect({ 4, 4 }, getTransform().getEvaluatedSize() - FVec2{ 8, 8 });
    focuser->setVisible(false);
    focuser->makeSlicebox({ 0.05f, 0.05f, 0.05f, 0.5f }, { 0, 0, 0, 0 }, BORDERS_ALL,
        { getContext()->getGraphics()->getDefaultSliceAtlas(), 3 });
}

void Button_t::mousePressed(InputButton button, FVec2 local_position)
{
    if (button == MOUSE_LEFT)
        box->makeSlicebox(BORDERS_ALL, { getContext()->getGraphics()->getDefaultSliceAtlas(), 1 });
}

void Button_t::mouseReleased(InputButton button, FVec2 local_position)
{
    if (button == MOUSE_LEFT)
        box->makeSlicebox(BORDERS_ALL, { getContext()->getGraphics()->getDefaultSliceAtlas(), 0 });
}

void Button_t::mouseEntered()
{
    if (getContext()->getInput()->isButtonDown(MOUSE_LEFT))
        box->makeSlicebox(BORDERS_ALL, { getContext()->getGraphics()->getDefaultSliceAtlas(), 1 });
}

void Button_t::mouseExited()
{ box->makeSlicebox(BORDERS_ALL, { getContext()->getGraphics()->getDefaultSliceAtlas(), 0 }); }


void Button_t::keyPressed(InputButton key)
{
    if (key == KEY_ENTER || key == KEY_KP_ENTER || key == ' ')
        box->makeSlicebox(BORDERS_ALL, { getContext()->getGraphics()->getDefaultSliceAtlas(), 1 });
}

void Button_t::keyReleased(InputButton key)
{
    if (key == KEY_ENTER || key == KEY_KP_ENTER || key == ' ')
        box->makeSlicebox(BORDERS_ALL, { getContext()->getGraphics()->getDefaultSliceAtlas(), 0 });
}

void Button_t::doRedraw()
{
    box->commitOrdering();
    text->commitOrdering();
    focuser->commitOrdering();
}

void Button_t::sizeChanged()
{
    box->setSize(getTransform().getEvaluatedSize());
    text->setRect({ 0, (getTransform().getEvaluatedSize().y - 16.0f) / 2.0f },
        getTransform().getEvaluatedSize());
    focuser->setSize(getTransform().getEvaluatedSize() - FVec2{ 8, 8 });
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
