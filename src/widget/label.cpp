#include "context.hpp"
#include "graphics.hpp"
#include "input.hpp"
#include "widget.hpp"

using namespace rgk;

///< @cond

void Label_t::setText(const std::string& str)
{
    makeText(text, str, { 0, 0, 0, 1 }, TextFormat{ .font_size = 16.0f, .align = ALIGN_LEFT },
        getContext()->getGraphics()->getDefaultFontAtlas());
}

void Label_t::construct()
{
    getTransform().setSize({ chars(16), pixels(20) });

    text = getContext()->getGraphics()->createPrimitive();
    text->setTransform(getTransform().getTransformPointer());
    text->position = FVec2{ 2, 2 };
    text->size     = getTransform().getEvaluatedSize() - FVec2{ 4, 4 };
    makeText(text, "Label", { 0, 0, 0, 1 }, TextFormat{ .font_size = 16.0f, .align = ALIGN_LEFT },
        getContext()->getGraphics()->getDefaultFontAtlas());
}

void Label_t::doRedraw() { text->commitOrdering(); }

void Label_t::sizeChanged()
{
    text->position = { 2, (getTransform().getEvaluatedSize().y - 16.0f) / 2.0f };
    text->size     = getTransform().getEvaluatedSize();
}

void Label_t::enabledChanged() { text->setVisible(isEnabled()); }

///< @endcond
