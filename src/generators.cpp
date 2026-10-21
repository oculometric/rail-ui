#include "rendering.hpp"

using namespace rgk;

void Context_t::makeSlicebox(Primitive& primitive, Texture atlas)
{ makeSlicebox(primitive, BORDERS_ALL, { 1, 1, 1, 1 }, { 0, 0, 0, 0 }, atlas); }

void Context_t::makeSlicebox(Primitive& primitive, FVec4 tint, Texture atlas)
{ makeSlicebox(primitive, BORDERS_ALL, tint, { 0, 0, 0, 0 }, atlas); }

void Context_t::makeSlicebox(Primitive& primitive, BorderFlags borders, Texture atlas)
{ makeSlicebox(primitive, borders, { 1, 1, 1, 1 }, { 0, 0, 0, 0 }, atlas); }

void Context_t::makeSlicebox(Primitive& primitive, BorderFlags borders, FVec4 tint, Texture atlas)
{ makeSlicebox(primitive, borders, tint, { 0, 0, 0, 0 }, atlas); }

void Context_t::makeSlicebox(Primitive& primitive, BorderFlags borders, FVec4 high_colour, FVec4 low_colour,
    Texture atlas)
{
    primitive->setGenerator(
        [borders, high_colour, low_colour, atlas](rgk::Texture& texture, rgk::Vertex* vbuffer,
            rgk::FVec2 position, rgk::FVec2 size) -> size_t
        {
            if (!vbuffer) return 1;

            texture = atlas;

            float bits = static_cast<float>((borders << 1) | 1);

            vbuffer[0] = {
                {    position.x,    position.y,             0,          bits },
                { high_colour.x, high_colour.y, high_colour.z, high_colour.w },
                {  low_colour.x,  low_colour.y,  low_colour.z,  low_colour.w },
                {             0,             0,        size.x,        size.y }
            };

            vbuffer[1] = {
                { position.x + size.x,    position.y,             0,          bits },
                {       high_colour.x, high_colour.y, high_colour.z, high_colour.w },
                {        low_colour.x,  low_colour.y,  low_colour.z,  low_colour.w },
                {                   1,             0,        size.x,        size.y }
            };

            vbuffer[2] = {
                {    position.x, position.y + size.y,             0,          bits },
                { high_colour.x,       high_colour.y, high_colour.z, high_colour.w },
                {  low_colour.x,        low_colour.y,  low_colour.z,  low_colour.w },
                {             0,                   1,        size.x,        size.y }
            };

            vbuffer[3] = {
                { position.x + size.x, position.y + size.y,             0,          bits },
                {       high_colour.x,       high_colour.y, high_colour.z, high_colour.w },
                {        low_colour.x,        low_colour.y,  low_colour.z,  low_colour.w },
                {                   1,                   1,        size.x,        size.y }
            };

            return 1;
        });
}

void Context_t::makeIcon(Primitive& primitive, size_t icon_index, Texture atlas, GridAtlasDesc atlas_desc)
{ makeIcon(primitive, icon_index, { 1, 1, 1, 1 }, { 0, 0, 0, 0 }, atlas, atlas_desc); }

void Context_t::makeIcon(Primitive& primitive, size_t icon_index, FVec4 tint, Texture atlas,
    GridAtlasDesc atlas_desc)
{ makeIcon(primitive, icon_index, tint, { 0, 0, 0, 0 }, atlas, atlas_desc); }

void Context_t::makeIcon(Primitive& primitive, size_t icon_index, FVec4 high_colour, FVec4 low_colour,
    Texture atlas, GridAtlasDesc atlas_desc)
{
    const FVec2 grid_frac = FVec2(atlas_desc.grid_pitch) / FVec2(atlas->getSize());
    const int width       = atlas->getSize().x / atlas_desc.grid_pitch.x;
    FVec2 uv_min =
        grid_frac * FVec2{ static_cast<float>(icon_index % width), static_cast<float>(icon_index / width) };
    uv_min += FVec2(atlas_desc.element_offset) / FVec2(atlas->getSize());
    const FVec2 uv_max = uv_min + (FVec2(atlas_desc.element_size) / FVec2(atlas->getSize()));

    makeIcon(primitive, uv_min, uv_max, high_colour, low_colour, atlas);
}

void Context_t::makeIcon(Primitive& primitive, FVec2 uv_min, FVec2 uv_max, FVec4 tint, Texture atlas)
{ makeIcon(primitive, uv_min, uv_max, tint, { 0, 0, 0, 0 }, atlas); }

void Context_t::makeIcon(Primitive& primitive, FVec2 uv_min, FVec2 uv_max, FVec4 high_colour,
    FVec4 low_colour, Texture atlas)
{
    primitive->setGenerator(
        [uv_min, uv_max, high_colour, low_colour, atlas](rgk::Texture& texture, rgk::Vertex* vbuffer,
            rgk::FVec2 position, rgk::FVec2 size) -> size_t
        {
            if (!vbuffer) return 1;

            texture = atlas;

            vbuffer[0] = {
                {    position.x,    position.y,             0,             0 },
                { high_colour.x, high_colour.y, high_colour.z, high_colour.w },
                {  low_colour.x,  low_colour.y,  low_colour.z,  low_colour.w },
                {      uv_min.x,      uv_min.y,        size.x,        size.y }
            };

            vbuffer[1] = {
                { position.x + size.x,    position.y,             0,             0 },
                {       high_colour.x, high_colour.y, high_colour.z, high_colour.w },
                {        low_colour.x,  low_colour.y,  low_colour.z,  low_colour.w },
                {            uv_max.x,      uv_min.y,        size.x,        size.y }
            };

            vbuffer[2] = {
                {    position.x, position.y + size.y,             0,             0 },
                { high_colour.x,       high_colour.y, high_colour.z, high_colour.w },
                {  low_colour.x,        low_colour.y,  low_colour.z,  low_colour.w },
                {      uv_min.x,            uv_max.y,        size.x,        size.y }
            };

            vbuffer[3] = {
                { position.x + size.x, position.y + size.y,             0,             0 },
                {       high_colour.x,       high_colour.y, high_colour.z, high_colour.w },
                {        low_colour.x,        low_colour.y,  low_colour.z,  low_colour.w },
                {            uv_max.x,            uv_max.y,        size.x,        size.y }
            };

            return 1;
        });
}

void Context_t::makeImage(Primitive& primitive, Texture texture)
{ makeImage(primitive, { 1, 1, 1, 1 }, texture); }

void Context_t::makeImage(Primitive& primitive, FVec4 tint, Texture texture)
{
    primitive->setGenerator(
        [tint, t = texture](rgk::Texture& texture, rgk::Vertex* vbuffer, rgk::FVec2 position,
            rgk::FVec2 size) -> size_t
        {
            if (!vbuffer) return 1;

            texture = t;

            vbuffer[0] = {
                { position.x, position.y,      0,      0 },
                {     tint.x,     tint.y, tint.z, tint.w },
                {          0,          0,      0,      0 },
                {          0,          0, size.x, size.y }
            };

            vbuffer[1] = {
                { position.x + size.x, position.y,      0,      0 },
                {              tint.x,     tint.y, tint.z, tint.w },
                {                   0,          0,      0,      0 },
                {                   1,          0, size.x, size.y }
            };

            vbuffer[2] = {
                { position.x, position.y + size.y,      0,      0 },
                {     tint.x,              tint.y, tint.z, tint.w },
                {          0,                   0,      0,      0 },
                {          0,                   1, size.x, size.y }
            };

            vbuffer[3] = {
                { position.x + size.x, position.y + size.y,      0,      0 },
                {              tint.x,              tint.y, tint.z, tint.w },
                {                   0,                   0,      0,      0 },
                {                   1,                   1, size.x, size.y }
            };

            return 1;
        });
}
