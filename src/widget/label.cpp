#include "context.hpp"
#include "graphics.hpp"
#include "input.hpp"
#include "widget.hpp"

using namespace rail;

///< @cond

void Label_t::setText(const std::string& str)
{
    text->makeText({ 0, 0, 0, 1 }, { 0, 0, 0, 0 }, str,
        GTextFormat{ .font_size = 16.0f, .align = ALIGN_LEFT },
        getContext()->getGraphics()->getDefaultFontAtlas());
}

void Label_t::construct()
{
    getTransform().setSize({ chars(16), pixels(20) });

    text = getContext()->getGraphics()->createPrimitive();
    text->setTransform(getTransform().getTransformPointer());
    text->setRect(FVec2{ 2, (getTransform().getEvaluatedSize().y - 16.0f) / 2.0f },
        getTransform().getEvaluatedSize() - FVec2{ 4, 4 });
    text->makeText("Label", GTextFormat{ .font_size = 16.0f, .align = ALIGN_LEFT },
        getContext()->getGraphics()->getDefaultFontAtlas());
}

void Label_t::doRedraw() { text->commitOrdering(); }

void Label_t::sizeChanged()
{
    text->setRect(FVec2{ 2, (getTransform().getEvaluatedSize().y - 16.0f) / 2.0f },
        getTransform().getEvaluatedSize() - FVec2{ 4, 4 });
}

void Label_t::enabledChanged() { text->setVisible(isEnabled()); }

///< @endcond
