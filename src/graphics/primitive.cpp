#include "graphics.hpp"

#include <cstring>

using namespace rail;

GDrawData::GDrawData()
{
    using_atlas = 0;
    new (&texture) GAtlasSimple();
    using_text   = false;
    border_flags = BORDER_ALL;
    icon_index   = 0;
}

#if _WIN32
#pragma warning(push)
#pragma warning(disable : 4583)
#endif
GDrawData::~GDrawData()
{
    if (using_atlas == 0) texture.~GAtlasSimple();
    else if (using_atlas == 1)
        grid_atlas.~GAtlasGrid();
    else if (using_atlas == 2)
        custom_atlas.~GAtlasFreeform();

    if (using_text)
    {
        text_format.~GTextFormat();
        text.~basic_string();
    }
}
#if _WIN32
#pragma warning(pop)
#endif

GAtlasSimple& GDrawData::getSimpleAtlas()
{
    if (using_atlas == 0) return texture;
    else if (using_atlas == 1)
        grid_atlas.~GAtlasGrid();
    else if (using_atlas == 2)
        custom_atlas.~GAtlasFreeform();
    using_atlas = 0;
    new (&texture) GAtlasSimple();
    return texture;
}

GAtlasSimple GDrawData::getSimpleAtlas() const
{
    if (using_atlas == 0) return texture;
    return GAtlasSimple();
}

GAtlasGrid& GDrawData::getGridAtlas()
{
    if (using_atlas == 1) return grid_atlas;
    else if (using_atlas == 0)
        texture.~GAtlasSimple();
    else if (using_atlas == 2)
        custom_atlas.~GAtlasFreeform();
    using_atlas = 1;
    new (&grid_atlas) GAtlasGrid();
    return grid_atlas;
}

GAtlasGrid GDrawData::getGridAtlas() const
{
    if (using_atlas == 1) return grid_atlas;
    return GAtlasGrid();
}

GAtlasFreeform& GDrawData::getCustomAtlas()
{
    if (using_atlas == 2) return custom_atlas;
    else if (using_atlas == 0)
        texture.~GAtlasSimple();
    else if (using_atlas == 1)
        grid_atlas.~GAtlasGrid();
    using_atlas = 2;
    new (&custom_atlas) GAtlasFreeform();
    return custom_atlas;
}

GAtlasFreeform GDrawData::getCustomAtlas() const
{
    if (using_atlas == 2) return custom_atlas;
    return GAtlasFreeform();
}

GBorder& GDrawData::getBorderFlags()
{
    if (!using_text) return border_flags;
    else
        text_format.~GTextFormat();
    using_text   = false;
    border_flags = BORDER_ALL;
    return border_flags;
}

GBorder GDrawData::getBorderFlags() const
{
    if (!using_text) return border_flags;
    return BORDER_ALL;
}

GTextFormat& GDrawData::getTextFormat()
{
    if (using_text) return text_format;
    using_text = true;
    new (&text_format) GTextFormat();
    return text_format;
}

GTextFormat GDrawData::getTextFormat() const
{
    if (using_text) return text_format;
    return GTextFormat();
}

uint16_t& GDrawData::getIconIndex()
{
    if (!using_text) return icon_index;
    else
        text.~basic_string();
    using_text = false;
    icon_index = 0;
    return icon_index;
}

uint16_t GDrawData::getIconIndex() const
{
    if (!using_text) return icon_index;
    return 0;
}

float& GDrawData::getLineThickness()
{
    if (!using_text) return line_thickness;
    else
        text.~basic_string();
    using_text     = false;
    line_thickness = 1.0f;
    return line_thickness;
}

float GDrawData::getLineThickness() const
{
    if (!using_text) return line_thickness;
    return 1.0f;
}

std::string& GDrawData::getText()
{
    if (using_text) return text;
    using_text = true;
    new (&text) std::string();
    return text;
}

std::string GDrawData::getText() const
{
    if (using_text) return text;
    return std::string();
}

GTexture GDrawData::getTexture() const
{
    if (using_atlas == 0) return texture.texture;
    else if (using_atlas == 1)
        return grid_atlas.texture.texture;
    else if (using_atlas == 2)
        return custom_atlas.texture.texture;
    RAIL_NEVER(true, "atlas mode for rail::GDrawData was invalid, this likely indicates heap corruption")
    return nullptr;
}

GPrimitive_t::GPrimitive_t(std::weak_ptr<Graphics_t> context)
{
#if RAIL_ENABLE_GRAPHICS
    owner = context;
    commitOrdering();
#endif
}

GPrimitive_t::~GPrimitive_t()
{
#if RAIL_ENABLE_GRAPHICS
    for (auto it = owner.lock()->allocated_primitives.begin();
        it != owner.lock()->allocated_primitives.end(); ++it)
    {
        if (it->expired())
        {
            owner.lock()->allocated_primitives.erase(it);
            return;
        }
    }
    RAIL_NEVER(true, "rail::GPrimitive could not be found in owner's allocated list")
#endif
}

void GPrimitive_t::setVisible(bool is_visible)
{
#if RAIL_ENABLE_GRAPHICS
    visible = is_visible;
    setParamsChangedFlag();
#endif
}

void GPrimitive_t::setClippingRect(FVec2 clip_min, FVec2 clip_max)
{
#if RAIL_ENABLE_GRAPHICS
    clip_start = clip_min;
    clip_end   = clip_max;
    setParamsChangedFlag();
#endif
}

void GPrimitive_t::clearClippingRect()
{
#if RAIL_ENABLE_GRAPHICS
    clip_start = { -1e10, -1e10 };
    clip_end   = { 1e10, 1e10 };
    setParamsChangedFlag();
#endif
}

void GPrimitive_t::setTransform(const FVec2* transform_ptr)
{
#if RAIL_ENABLE_GRAPHICS
    transform_pointer = transform_ptr;
    setParamsChangedFlag();
#endif
}

void GPrimitive_t::setGenerator(Generator generator)
{
#if RAIL_ENABLE_GRAPHICS
    if (geometry_generator == generator) return;
    geometry_generator = generator;
    setParamsChangedFlag();
#endif
}

void GPrimitive_t::commitOrdering()
{
#if RAIL_ENABLE_GRAPHICS
    size_t new_index = owner.lock()->primitive_index_marker++;
    if (new_index == ordering_index) return;
    ordering_index = new_index;
    setOrderChangedFlag();
#endif
}

void GPrimitive_t::setParamsChangedFlag()
{
#if RAIL_ENABLE_GRAPHICS
    modifications = static_cast<GDirtyState>(modifications | DIRTY_STATE_MODIFIED);
#endif
}

void GPrimitive_t::setQuadCountChangedFlag()
{
#if RAIL_ENABLE_GRAPHICS
    modifications =
        static_cast<GDirtyState>(modifications | DIRTY_STATE_COUNT_CHANGED | DIRTY_STATE_MODIFIED);
#endif
}

void GPrimitive_t::setOrderChangedFlag()
{
#if RAIL_ENABLE_GRAPHICS
    modifications = static_cast<GDirtyState>(
        modifications | DIRTY_STATE_REORDERED | DIRTY_STATE_COUNT_CHANGED | DIRTY_STATE_MODIFIED);
#endif
}

GDirtyState GPrimitive_t::getModificationFlags() const
{
#if RAIL_ENABLE_GRAPHICS
    return modifications;
#else
    return DIRTY_STATE_UNMODIFIED;
#endif
}

void GPrimitive_t::setPosition(FVec2 local_position_pixels)
{
#if RAIL_ENABLE_GRAPHICS
    if (data.position == local_position_pixels) return;
    data.position = local_position_pixels;
    setParamsChangedFlag();
#endif
}

void GPrimitive_t::setSize(FVec2 size_pixels)
{
#if RAIL_ENABLE_GRAPHICS
    if (data.size == size_pixels) return;
    data.size = size_pixels;
    setParamsChangedFlag();
#endif
}

void GPrimitive_t::setRect(FVec2 local_position_pixels, FVec2 size_pixels)
{
#if RAIL_ENABLE_GRAPHICS
    setPosition(local_position_pixels);
    setSize(size_pixels);
#endif
}

void GPrimitive_t::setTint(FVec4 tint)
{
#if RAIL_ENABLE_GRAPHICS
    setBlend(tint, { 0, 0, 0, 0 });
#endif
}

void GPrimitive_t::setBlend(FVec4 high_colour, FVec4 low_colour)
{
#if RAIL_ENABLE_GRAPHICS
    if (data.blend_max_colour == high_colour && data.blend_min_colour == low_colour) return;
    data.blend_max_colour = high_colour;
    data.blend_min_colour = low_colour;
    setParamsChangedFlag();
#endif
}

size_t GPrimitive_t::generateGeometry(GTexture& texture, GVertex* buffer, float z, bool snap)
{
#if RAIL_ENABLE_GRAPHICS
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

        GVertex verts[4];
        memcpy(verts, buffer + i, sizeof(GVertex) * 4);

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
#else
    return 0;
#endif
}

void GPrimitive_t::resetModificationFlags()
{
#if RAIL_ENABLE_GRAPHICS
    modifications = DIRTY_STATE_UNMODIFIED;
#endif
}
