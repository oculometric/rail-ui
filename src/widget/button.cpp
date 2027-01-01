#include "context.hpp"
#include "graphics.hpp"
#include "input.hpp"
#include "screenplay.hpp"
#include "widget.hpp"

using namespace rail;

#if RAIL_ENABLE_WIDGETS

///< @cond

void Button_t::setText(const std::string& str)
{
    label_text = str;
    text->makeText(label_text,
        GTextFormat{ .font_size = 16.0f, .align = ALIGN_CENTER, .flags = TEXT_FLAG_BOLD },
        getContext()->getGraphics()->getDefaultFontAtlas());
}

void Button_t::setCallback(void (*callback)(void)) { click_callback = callback; }

void Button_t::applyParams(const std::vector<SConstructorArgument>& arguments)
{
    for (const SConstructorArgument& arg : arguments)
    {
        if (arg.match("text", ARGUMENT_TYPE_STRING)) setText(arg.string_value);
        else
        {
            RAIL_CHECK(true, "rail::Button unrecognised argument")
        }
    }
}

const char* Button_t::getTypeIDName() const { return "Button"; }

size_t Button_t::getArgumentIDCount() const { return 1; }

const char* Button_t::getArgumentIDName(size_t index) const { return "text"; }

void Button_t::construct()
{
    box = getContext()->getGraphics()->createPrimitive();
    box->setTransform(getTransform().getTransformPointer());
    box->setRect({ 0, 0 }, getTransform().getEvaluatedSize());
    box->makeSlicebox(BORDER_ALL, { getContext()->getGraphics()->getDefaultSliceAtlas(), 0 });

    text = getContext()->getGraphics()->createPrimitive();
    text->setTransform(getTransform().getTransformPointer());
    text->setRect({ 0, (getTransform().getEvaluatedSize().y - 16.0f) / 2.0f },
        getTransform().getEvaluatedSize());
    label_text = "Button";
    text->makeText({ 0, 0, 0, 1 }, { 0, 0, 0, 0 }, label_text,
        GTextFormat{ .font_size = 16.0f, .align = ALIGN_CENTER, .flags = TEXT_FLAG_BOLD },
        getContext()->getGraphics()->getDefaultFontAtlas());

    focuser = getContext()->getGraphics()->createPrimitive();
    focuser->setTransform(getTransform().getTransformPointer());
    focuser->setRect({ 4, 4 }, getTransform().getEvaluatedSize() - FVec2{ 8, 8 });
    focuser->setVisible(false);
    focuser->makeSlicebox({ 0.05f, 0.05f, 0.05f, 0.5f }, { 0, 0, 0, 0 }, BORDER_ALL,
        { getContext()->getGraphics()->getDefaultSliceAtlas(), 3 });
}

void Button_t::doUpdate()
{
    if (pressed_started && !getContext()->getInput()->isButtonDown(MOUSE_LEFT)) pressed_started = false;
}

void Button_t::mousePressed(IButton button, FVec2 local_position)
{
    if (button == MOUSE_LEFT)
    {
        pressed_started = true;
        box->makeSlicebox(BORDER_ALL, { getContext()->getGraphics()->getDefaultSliceAtlas(), 1 });
    }
}

void Button_t::mouseReleased(IButton button, FVec2 local_position)
{
    if (button == MOUSE_LEFT)
    {
        pressed_started = false;
        box->makeSlicebox(BORDER_ALL, { getContext()->getGraphics()->getDefaultSliceAtlas(), 0 });
    }
}

void Button_t::mouseClicked(IButton button, FVec2 local_position)
{
    if (button == MOUSE_LEFT && click_callback) click_callback();
}

void Button_t::mouseEntered()
{
    if (getContext()->getInput()->isButtonDown(MOUSE_LEFT))
    {
        if (pressed_started)
            box->makeSlicebox(BORDER_ALL, { getContext()->getGraphics()->getDefaultSliceAtlas(), 1 });
    }
}

void Button_t::mouseExited()
{ box->makeSlicebox(BORDER_ALL, { getContext()->getGraphics()->getDefaultSliceAtlas(), 0 }); }

void Button_t::keyPressed(IButton key)
{
    if (key == KEY_ENTER || key == KEY_KP_ENTER || key == ' ')
        box->makeSlicebox(BORDER_ALL, { getContext()->getGraphics()->getDefaultSliceAtlas(), 1 });
}

void Button_t::keyReleased(IButton key)
{
    if (key == KEY_ENTER || key == KEY_KP_ENTER || key == ' ')
    {
        box->makeSlicebox(BORDER_ALL, { getContext()->getGraphics()->getDefaultSliceAtlas(), 0 });
        if (click_callback) click_callback();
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

CCursor Button_t::getDesiredCursor() { return CURSOR_HAND; }

bool Button_t::isFocusable() { return true; }

///< @endcond

#endif
