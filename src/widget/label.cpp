#include "context.hpp"
#include "graphics.hpp"
#include "input.hpp"
#include "screenplay.hpp"
#include "widget.hpp"

using namespace rail;

#if RAIL_ENABLE_WIDGETS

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

void Label_t::applyParams(const std::vector<SConstructorArgument>& arguments)
{
    for (const SConstructorArgument& arg : arguments)
    {
        if (arg.match("text", ARGUMENT_TYPE_STRING)) setText(arg.string_value);
        else if (arg.match("verticalAlign", ARGUMENT_TYPE_INTEGER))
            setAlignment(static_cast<WVerticalAlign>(arg.int_vector.x));
        else if (arg.match("horizontalAlign", ARGUMENT_TYPE_INTEGER))
        {
            format.align = static_cast<GAlign>(arg.int_vector.x);
            setFormatting(format);
        }
        else if (arg.match("wrap", ARGUMENT_TYPE_INTEGER))
        {
            if (arg.int_vector.x) format.flags = format.flags | TEXT_FLAG_WRAP;
            else
                format.flags = format.flags & ~TEXT_FLAG_WRAP;
            setFormatting(format);
        }
        else if (arg.match("italic", ARGUMENT_TYPE_INTEGER))
        {
            if (arg.int_vector.x) format.flags = format.flags | TEXT_FLAG_ITALIC;
            else
                format.flags = format.flags & ~TEXT_FLAG_ITALIC;
            setFormatting(format);
        }
        else if (arg.match("bold", ARGUMENT_TYPE_INTEGER))
        {
            if (arg.int_vector.x) format.flags = format.flags | TEXT_FLAG_BOLD;
            else
                format.flags = format.flags & ~TEXT_FLAG_BOLD;
            setFormatting(format);
        }
        else if (arg.match("fontSize", ARGUMENT_TYPE_FLOAT))
        {
            format.font_size = arg.float_vector.x;
            setFormatting(format);
        }
        else
        {
            RAIL_CHECK(true, "rail::Label unrecognised argument")
        }
    }
}

const char* Label_t::getTypeIDName() const { return "Label"; }

size_t Label_t::getArgumentIDCount() const { return 7; }

static const char* argument_ids[7] = { "text", "verticalAlign", "horizontalAlign", "wrap", "italic", "bold",
    "fontSize" };

const char* Label_t::getArgumentIDName(size_t index) const { return argument_ids[index]; }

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

#endif
