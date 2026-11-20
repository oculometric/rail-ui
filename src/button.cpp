#include "context.hpp"
#include "graphics.hpp"
#include "input.hpp"
#include "widget.hpp"

#include <iostream>

using namespace rgk;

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
}

void Button_t::mousePressed(InputButton button, FVec2 local_position)
{ makeSlicebox(box, getContext()->getGraphics()->getDefaultSliceAtlas(), 1); }

void Button_t::mouseReleased(InputButton button, FVec2 local_position)
{ makeSlicebox(box, getContext()->getGraphics()->getDefaultSliceAtlas(), 0); }

void Button_t::doRedraw()
{
    box->commitOrdering();
    text->commitOrdering();
}

void Button_t::sizeChanged()
{
    box->size      = getTransform().getEvaluatedSize();
    text->position = { 0, (getTransform().getEvaluatedSize().y - 16.0f) / 2.0f };
    text->size     = getTransform().getEvaluatedSize();
}

void Button_t::enabledChanged()
{
    box->setVisible(getEnabled());
    text->setVisible(getEnabled());
}