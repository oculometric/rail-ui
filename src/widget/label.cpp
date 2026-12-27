#include "context.hpp"
#include "graphics.hpp"
#include "input.hpp"
#include "widget.hpp"

using namespace rail;

///< @cond

void Label_t::setText(const std::string& str)
{
    text_str = str;
    updatePrimitiveData();
}

void Label_t::setFormatting(const GTextFormat& formatting)
{
    format = formatting;
    updatePrimitiveData();
}

void Label_t::setAlignment(WVerticalAlign vertical)
{
    vertical_alignment = vertical;
    updatePrimitiveRect();
}

const char* Label_t::getTypeIDName() const { return "Label"; }

void Label_t::construct()
{
    getTransform().setSize({ chars(16), pixels(20) });
    format   = GTextFormat{ .font_size = 16.0f, .align = ALIGN_LEFT };
    text_str = "Label";

    text = getContext()->getGraphics()->createPrimitive();
    text->setTransform(getTransform().getTransformPointer());
    updatePrimitiveRect();
    text->setBlend({ 0, 0, 0, 1 }, { 0, 0, 0, 0 });
    updatePrimitiveData();
}

void Label_t::doRedraw() { text->commitOrdering(); }

void Label_t::sizeChanged() { updatePrimitiveRect(); }

void Label_t::enabledChanged() { text->setVisible(isEnabled()); }

void Label_t::updatePrimitiveRect()
{
    switch (vertical_alignment)
    {
    case VERTICAL_ALIGN_TOP:
        text->setRect(FVec2{ 2, 2 }, getTransform().getEvaluatedSize() - FVec2{ 4, 4 });
        break;
    case VERTICAL_ALIGN_MIDDLE:
        text->setRect(FVec2{ 2, (getTransform().getEvaluatedSize().y - 16) / 2 },
            getTransform().getEvaluatedSize() - FVec2{ 4, 4 });
        break;
    case VERTICAL_ALIGN_BOTTOM:
        text->setRect(FVec2{ 2, (getTransform().getEvaluatedSize().y - 16) - 2 },
            getTransform().getEvaluatedSize() - FVec2{ 4, 4 });
        break;
    default: RAIL_CHECK(true, "invalid rail::WVerticalAlign value!")
    }
}

void Label_t::updatePrimitiveData()
{ text->makeText(text_str, format, getContext()->getGraphics()->getDefaultFontAtlas()); }

///< @endcond
