#include "graphics.hpp"

#include <cstring>

using namespace rgk;

PrimitiveData::PrimitiveData()
{
    using_atlas = 0;
    new (&texture) SimpleAtlas();
    using_text   = false;
    border_flags = BORDERS_ALL;
    icon_index   = 0;
}

#if _WIN32
#pragma warning(push)
#pragma warning(disable : 4583)
#endif
PrimitiveData::~PrimitiveData()
{
    if (using_atlas == 0) texture.~SimpleAtlas();
    else if (using_atlas == 1)
        grid_atlas.~GridAtlas();
    else if (using_atlas == 2)
        custom_atlas.~CustomAtlas();

    if (using_text)
    {
        text_format.~TextFormat();
        text.~basic_string();
    }
}
#if _WIN32
#pragma warning(pop)
#endif

SimpleAtlas& PrimitiveData::getSimpleAtlas()
{
    if (using_atlas == 0) return texture;
    else if (using_atlas == 1)
        grid_atlas.~GridAtlas();
    else if (using_atlas == 2)
        custom_atlas.~CustomAtlas();
    using_atlas = 0;
    new (&texture) SimpleAtlas();
    return texture;
}

SimpleAtlas PrimitiveData::getSimpleAtlas() const
{
    if (using_atlas == 0) return texture;
    return SimpleAtlas();
}

GridAtlas& PrimitiveData::getGridAtlas()
{
    if (using_atlas == 1) return grid_atlas;
    else if (using_atlas == 0)
        texture.~SimpleAtlas();
    else if (using_atlas == 2)
        custom_atlas.~CustomAtlas();
    using_atlas = 1;
    new (&grid_atlas) GridAtlas();
    return grid_atlas;
}

GridAtlas PrimitiveData::getGridAtlas() const
{
    if (using_atlas == 1) return grid_atlas;
    return GridAtlas();
}

CustomAtlas& PrimitiveData::getCustomAtlas()
{
    if (using_atlas == 2) return custom_atlas;
    else if (using_atlas == 0)
        texture.~SimpleAtlas();
    else if (using_atlas == 1)
        grid_atlas.~GridAtlas();
    using_atlas = 2;
    new (&custom_atlas) CustomAtlas();
    return custom_atlas;
}

CustomAtlas PrimitiveData::getCustomAtlas() const
{
    if (using_atlas == 2) return custom_atlas;
    return CustomAtlas();
}

BorderFlags& PrimitiveData::getBorderFlags()
{
    if (!using_text) return border_flags;
    else
        text_format.~TextFormat();
    using_text   = false;
    border_flags = BORDERS_ALL;
    return border_flags;
}

BorderFlags PrimitiveData::getBorderFlags() const
{
    if (!using_text) return border_flags;
    return BORDERS_ALL;
}

TextFormat& PrimitiveData::getTextFormat()
{
    if (using_text) return text_format;
    using_text = true;
    new (&text_format) TextFormat();
    return text_format;
}

TextFormat PrimitiveData::getTextFormat() const
{
    if (using_text) return text_format;
    return TextFormat();
}

uint16_t& PrimitiveData::getIconIndex()
{
    if (!using_text) return icon_index;
    else
        text.~basic_string();
    using_text = false;
    icon_index = 0;
    return icon_index;
}

uint16_t PrimitiveData::getIconIndex() const
{
    if (!using_text) return icon_index;
    return 0;
}

float& PrimitiveData::getLineThickness()
{
    if (!using_text) return line_thickness;
    else
        text.~basic_string();
    using_text     = false;
    line_thickness = 1.0f;
    return line_thickness;
}

float PrimitiveData::getLineThickness() const
{
    if (!using_text) return line_thickness;
    return 1.0f;
}

std::string& PrimitiveData::getText()
{
    if (using_text) return text;
    using_text = true;
    new (&text) std::string();
    return text;
}

std::string PrimitiveData::getText() const
{
    if (using_text) return text;
    return std::string();
}

Texture PrimitiveData::getTexture() const
{
    if (using_atlas == 0) return texture.texture;
    else if (using_atlas == 1)
        return grid_atlas.texture.texture;
    else if (using_atlas == 2)
        return custom_atlas.texture.texture;
    RGK_NEVER(true, "atlas mode for rgk::PrimitiveData was invalid, this likely indicates heap corruption")
    return nullptr;
}

Primitive_t::Primitive_t(std::weak_ptr<Graphics_t> context)
{
    owner = context;
    commitOrdering();
}

Primitive_t::~Primitive_t()
{
    for (auto it = owner.lock()->allocated_primitives.begin();
        it != owner.lock()->allocated_primitives.end(); ++it)
    {
        if (it->expired())
        {
            owner.lock()->allocated_primitives.erase(it);
            return;
        }
    }
    RGK_NEVER(true, "rgk::Primitive could not be found in owner's allocated list")
}

void Primitive_t::setVisible(bool is_visible)
{
    visible = is_visible;
    setParamsChangedFlag();
}

void Primitive_t::setClippingRect(FVec2 clip_min, FVec2 clip_max)
{
    clip_start = clip_min;
    clip_end   = clip_max;
    setParamsChangedFlag();
}

void Primitive_t::clearClippingRect()
{
    clip_start = { -1e10, -1e10 };
    clip_end   = { 1e10, 1e10 };
    setParamsChangedFlag();
}

void Primitive_t::setTransform(const FVec2* transform_ptr)
{
    transform_pointer = transform_ptr;
    setParamsChangedFlag();
}

void Primitive_t::setGenerator(GeometryGenerator generator)
{
    if (geometry_generator == generator) return;
    geometry_generator = generator;
    setParamsChangedFlag();
}

void Primitive_t::commitOrdering()
{
    size_t new_index = owner.lock()->primitive_index_marker++;
    if (new_index == ordering_index) return;
    ordering_index = new_index;
    setOrderChangedFlag();
}

void Primitive_t::setParamsChangedFlag()
{ modifications = static_cast<PrimitiveModifyFlags>(modifications | PRIMITIVE_MODIFIED_IN_PLACE); }

void Primitive_t::setQuadCountChangedFlag()
{
    modifications = static_cast<PrimitiveModifyFlags>(
        modifications | PRIMITIVE_MODIFIED_QUAD_COUNT | PRIMITIVE_MODIFIED_IN_PLACE);
}

void Primitive_t::setOrderChangedFlag()
{
    modifications =
        static_cast<PrimitiveModifyFlags>(modifications | PRIMITIVE_MODIFIED_ORDER |
                                          PRIMITIVE_MODIFIED_QUAD_COUNT | PRIMITIVE_MODIFIED_IN_PLACE);
}

PrimitiveModifyFlags Primitive_t::getModificationFlags() const { return modifications; }

void Primitive_t::setPosition(FVec2 local_position_pixels)
{
    if (data.position == local_position_pixels) return;
    data.position = local_position_pixels;
    setParamsChangedFlag();
}

void Primitive_t::setSize(FVec2 size_pixels)
{
    if (data.size == size_pixels) return;
    data.size = size_pixels;
    setParamsChangedFlag();
}

void Primitive_t::setRect(FVec2 local_position_pixels, FVec2 size_pixels)
{
    setPosition(local_position_pixels);
    setSize(size_pixels);
}

void Primitive_t::setTint(FVec4 tint) { setBlend(tint, { 0, 0, 0, 0 }); }

void Primitive_t::setBlend(FVec4 high_colour, FVec4 low_colour)
{
    if (data.blend_max_colour == high_colour && data.blend_min_colour == low_colour) return;
    data.blend_max_colour = high_colour;
    data.blend_min_colour = low_colour;
    setParamsChangedFlag();
}

size_t Primitive_t::generateGeometry(Texture& texture, Vertex* buffer, float z, bool snap)
{
    if (!geometry_generator) return 0;

    if (data.getTexture()) texture = data.getTexture();

    size_t count = 0;
    if (geometry_generator) count = geometry_generator(visible ? buffer : nullptr, data);

    if (count != last_known_quad_count)
    {
        last_known_quad_count = count;
        setQuadCountChangedFlag();
    }
    const FVec2 offset = transform_pointer ? (*transform_pointer) : FVec2{ 0, 0 };
    if (offset != last_known_offset)
    {
        last_known_offset = offset;
        setParamsChangedFlag();
    }

    if (!buffer) { return count; }
    if (!visible)
    {
        for (size_t i = 0; i < count * 4; ++i) buffer[i].position_and_flags.xy(FVec2{ -1e5, -1e5 });
        return count;
    }

    for (size_t i = 0; i < count * 4; i += 4)
    {
        FVec2 quad_min = (buffer[i].position_and_flags.xy())
                             .min(buffer[i + 1].position_and_flags.xy())
                             .min(buffer[i + 2].position_and_flags.xy())
                             .min(buffer[i + 3].position_and_flags.xy());
        FVec2 quad_max = (buffer[i].position_and_flags.xy())
                             .max(buffer[i + 1].position_and_flags.xy())
                             .max(buffer[i + 2].position_and_flags.xy())
                             .max(buffer[i + 3].position_and_flags.xy());

        if ((quad_max.x < clip_start.x) || (quad_max.y < clip_start.y) || (quad_min.x > clip_end.x) ||
            (quad_min.y > clip_end.y))
        {
            buffer[i].position_and_flags.xy(FVec2{ -1e5, -1e5 });
            buffer[i + 1].position_and_flags.xy(FVec2{ -1e5, -1e5 });
            buffer[i + 2].position_and_flags.xy(FVec2{ -1e5, -1e5 });
            buffer[i + 3].position_and_flags.xy(FVec2{ -1e5, -1e5 });

            continue;
        }

        Vertex verts[4];
        memcpy(verts, buffer + i, sizeof(Vertex) * 4);

        FVec2 clip_tl_pos = (clip_start - quad_min).max({ 0, 0 });
        FVec2 clip_br_pos = (quad_max - clip_end).max({ 0, 0 });

        FVec2 lerp_tl = clip_tl_pos / (quad_max - quad_min);
        FVec2 lerp_br = FVec2{ 1, 1 } - (clip_br_pos / (quad_max - quad_min));

        auto lerp_2d = [&](FVec4 top_left, FVec4 top_right, FVec4 bottom_left, FVec4 bottom_right,
                           FVec2 lerp) -> FVec4
        {
            return (((top_left * (1.0f - lerp.x)) + (top_right * lerp.x)) * (1.0f - lerp.y)) +
                   (((bottom_left * (1.0f - lerp.x)) + (bottom_right * lerp.x)) * lerp.y);
        };

        auto lerp_vtx = [&](size_t j, FVec2 lerp_coord, FVec2 position_offset)
        {
            buffer[j].position_and_flags.x += position_offset.x;
            buffer[j].position_and_flags.y += position_offset.y;
            buffer[j].uv_and_size       = lerp_2d(verts[0].uv_and_size, verts[1].uv_and_size,
                verts[2].uv_and_size, verts[3].uv_and_size, lerp_coord);
            buffer[j].colour_foreground = lerp_2d(verts[0].colour_foreground, verts[1].colour_foreground,
                verts[2].colour_foreground, verts[3].colour_foreground, lerp_coord);
            buffer[j].colour_background = lerp_2d(verts[0].colour_background, verts[1].colour_background,
                verts[2].colour_background, verts[3].colour_background, lerp_coord);
        };

        lerp_vtx(i, lerp_tl, clip_tl_pos);
        lerp_vtx(i + 1, { lerp_br.x, lerp_tl.y }, { -clip_br_pos.x, clip_tl_pos.y });
        lerp_vtx(i + 2, { lerp_tl.x, lerp_br.y }, { clip_tl_pos.x, -clip_br_pos.y });
        lerp_vtx(i + 3, lerp_br, -clip_br_pos);

        buffer[i].position_and_flags.z     = z;
        buffer[i + 1].position_and_flags.z = z;
        buffer[i + 2].position_and_flags.z = z;
        buffer[i + 3].position_and_flags.z = z;
    }

    for (size_t i = 0; i < count * 4; ++i)
    {
        buffer[i].position_and_flags += { offset.x, offset.y, 0, 0 };
        if (snap) buffer[i].position_and_flags.xy(buffer[i].position_and_flags.xy().round());
    }

    return count;
}

void Primitive_t::resetModificationFlags() { modifications = PRIMITIVE_UNMODIFIED; }
