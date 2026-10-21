#include "rendering.hpp"

using namespace rgk;

void Context_t::makeSlicebox(Primitive& primitive, Texture atlas)
{ makeSlicebox(primitive, BORDERS_ALL, { 1, 1, 1 }, { 0, 0, 0 }, atlas); }

void Context_t::makeSlicebox(Primitive& primitive, FVec3 tint, Texture atlas)
{ makeSlicebox(primitive, BORDERS_ALL, tint, { 0, 0, 0 }, atlas); }

void Context_t::makeSlicebox(Primitive& primitive, BorderFlags borders, Texture atlas)
{ makeSlicebox(primitive, borders, { 1, 1, 1 }, { 0, 0, 0 }, atlas); }

void Context_t::makeSlicebox(Primitive& primitive, BorderFlags borders, FVec3 tint, Texture atlas)
{ makeSlicebox(primitive, borders, tint, { 0, 0, 0 }, atlas); }

void Context_t::makeSlicebox(Primitive& primitive, BorderFlags borders, FVec3 high_colour, FVec3 low_colour,
    Texture atlas)
{
    primitive->setGenerator(
        [borders, high_colour, low_colour, atlas](rgk::Texture& texture, rgk::Vertex* vbuffer,
            rgk::FVec2 position, rgk::FVec2 size) -> size_t
        {
            if (!vbuffer) return 1;

            texture = atlas;

            vbuffer[0] = {
                {    position.x,    position.y,             0, (float)((borders << 1) | 1) },
                { high_colour.x, high_colour.y, high_colour.z,                           1 },
                {  low_colour.x,  low_colour.y,  low_colour.z,                           0 },
                {             0,             0,        size.x,                      size.y }
            };

            vbuffer[1] = {
                { position.x + size.x,    position.y,             0, (float)((borders << 1) | 1) },
                {       high_colour.x, high_colour.y, high_colour.z,                           1 },
                {        low_colour.x,  low_colour.y,  low_colour.z,                           0 },
                {                   1,             0,        size.x,                      size.y }
            };

            vbuffer[2] = {
                {    position.x, position.y + size.y,             0, (float)((borders << 1) | 1) },
                { high_colour.x,       high_colour.y, high_colour.z,                           1 },
                {  low_colour.x,        low_colour.y,  low_colour.z,                           0 },
                {             0,                   1,        size.x,                      size.y }
            };

            vbuffer[3] = {
                { position.x + size.x, position.y + size.y,             0, (float)((borders << 1) | 1) },
                {       high_colour.x,       high_colour.y, high_colour.z,                           1 },
                {        low_colour.x,        low_colour.y,  low_colour.z,                           0 },
                {                   1,                   1,        size.x,                      size.y }
            };

            return 1;
        });
}