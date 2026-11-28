#include "graphics.hpp"

#include <cstring>

using namespace rgk;

Primitive_t::Primitive_t(std::weak_ptr<Graphics_t> context)
{
    owner = context;
    commitOrdering();
    setGenerator(
        [](Texture& texture, Vertex* vbuffer, FVec2 pos, FVec2 sz) -> size_t
        {
            if (!vbuffer) return 1;

            vbuffer[0] = {
                { pos.x, pos.y,    0,    0 },
                {     1,     1,    1,    1 },
                {     0,     0,    0,    0 },
                {     0,     0, sz.x, sz.y }
            };

            vbuffer[1] = {
                { pos.x + sz.x, pos.y,    0,    0 },
                {            1,     1,    1,    1 },
                {            0,     0,    0,    0 },
                {            1,     0, sz.x, sz.y }
            };

            vbuffer[2] = {
                { pos.x, pos.y + sz.y,    0,    0 },
                {     1,            1,    1,    1 },
                {     0,            0,    0,    0 },
                {     0,            1, sz.x, sz.y }
            };

            vbuffer[3] = {
                { pos.x + sz.x, pos.y + sz.y,    0,    0 },
                {            1,            1,    1,    1 },
                {            0,            0,    0,    0 },
                {            1,            1, sz.x, sz.y }
            };

            return 1;
        });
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

size_t Primitive_t::generateGeometry(Texture& texture, Vertex* buffer, float z, bool snap)
{
    if (!geometry_generator) return 0;

    size_t count = geometry_generator(texture, visible ? buffer : nullptr, position, size);

    if (!buffer)
    {
        FVec2 offset = transform_pointer ? (*transform_pointer) : FVec2{ 0, 0 };
        if (count != last_known_quad_count)
        {
            last_known_quad_count = count;
            setQuadCountChangedFlag();
        }
        if (offset != last_known_offset)
        {
            last_known_offset = offset;
            setParamsChangedFlag();
        }
        return count;
    }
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

    FVec2 transform = transform_pointer ? *transform_pointer : FVec2{ 0, 0 };
    for (size_t i = 0; i < count * 4; ++i)
    {
        buffer[i].position_and_flags += { transform.x, transform.y, 0, 0 };
        if (snap) buffer[i].position_and_flags.xy(buffer[i].position_and_flags.xy().round());
    }

    return count;
}

void Primitive_t::resetModificationFlags() { modifications = PRIMITIVE_UNMODIFIED; }
