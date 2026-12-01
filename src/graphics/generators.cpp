#include "graphics.hpp"

using namespace rgk;

///< @cond

static size_t sliceGenerator(Vertex* vbuffer, const PrimitiveData& data)
{
    if (!vbuffer) return 1;

    uint32_t ibits = 1;                                                    // slice enable flag
    ibits |= static_cast<uint32_t>(data.getBorderFlags()) << 1;            // border flags
    ibits |= static_cast<uint32_t>(data.getSimpleAtlas().base_layer) << 5; // layer
    float bits = static_cast<float>(ibits);

    vbuffer[0] = {
        { data.position, { 0, bits } }, // position, 0, bits
        data.blend_max_colour, // high colour
        data.blend_min_colour, // low colour
        {      { 0, 0 },   data.size }  // uv, size
    };

    vbuffer[1] = {
        { data.position + FVec2{ data.size.x, 0 }, { 0, bits } }, // position, 0, bits
        data.blend_max_colour, // high colour
        data.blend_min_colour, // low colour
        {                                { 1, 0 },   data.size }  // uv, size
    };

    vbuffer[2] = {
        { data.position + FVec2{ 0, data.size.y }, { 0, bits } }, // position, 0, bits
        data.blend_max_colour, // high colour
        data.blend_min_colour, // low colour
        {                                { 0, 1 },   data.size }  // uv, size
    };

    vbuffer[3] = {
        { data.position + data.size, { 0, bits } }, // position, 0, bits
        data.blend_max_colour, // high colour
        data.blend_min_colour, // low colour
        {                  { 1, 1 },   data.size }  // uv, size
    };

    return 1;
}

void Primitive_t::makeSlicebox(BorderFlags borders, SimpleAtlas atlas)
{
    data.getSimpleAtlas() = atlas;
    data.getBorderFlags() = borders;
    setParamsChangedFlag();
    setGenerator(sliceGenerator);
}

void Primitive_t::makeSlicebox(FVec4 high_colour, FVec4 low_colour, BorderFlags borders, SimpleAtlas atlas)
{
    setBlend(high_colour, low_colour);
    makeSlicebox(borders, atlas);
}

// void rgk::makeSlicebox(Primitive& primitive, Texture atlas, uint32_t layer)
// { makeSlicebox(primitive, BORDERS_ALL, { 1, 1, 1, 1 }, { 0, 0, 0, 0 }, atlas, layer); }

// void rgk::makeSlicebox(Primitive& primitive, FVec4 tint, Texture atlas, uint32_t layer)
// { makeSlicebox(primitive, BORDERS_ALL, tint, { 0, 0, 0, 0 }, atlas, layer); }

// void rgk::makeSlicebox(Primitive& primitive, BorderFlags borders, Texture atlas, uint32_t layer)
// { makeSlicebox(primitive, borders, { 1, 1, 1, 1 }, { 0, 0, 0, 0 }, atlas, layer); }

// void rgk::makeSlicebox(Primitive& primitive, BorderFlags borders, FVec4 tint, Texture atlas, uint32_t
// layer) { makeSlicebox(primitive, borders, tint, { 0, 0, 0, 0 }, atlas, layer); }

// void rgk::makeSlicebox(Primitive& primitive, BorderFlags borders, FVec4 high_colour, FVec4 low_colour,
//     Texture atlas, uint32_t layer)
// {
//     RGK_CHECK(!primitive, "uninitialised rgk::Primitive passed to generator constructor")

//     primitive->setGenerator(
//         [borders, high_colour, low_colour, atlas, layer](rgk::Texture& texture, rgk::Vertex* vbuffer,
//             rgk::FVec2 position, rgk::FVec2 size) -> size_t
//         {
//             texture = atlas;

//             if (!vbuffer) return 1;

//             float bits = static_cast<float>((layer << 5) | static_cast<uint32_t>(borders << 1) | 1);

//             vbuffer[0] = {
//                 {    position.x,    position.y,             0,          bits },
//                 { high_colour.x, high_colour.y, high_colour.z, high_colour.w },
//                 {  low_colour.x,  low_colour.y,  low_colour.z,  low_colour.w },
//                 {             0,             0,        size.x,        size.y }
//             };

//             vbuffer[1] = {
//                 { position.x + size.x,    position.y,             0,          bits },
//                 {       high_colour.x, high_colour.y, high_colour.z, high_colour.w },
//                 {        low_colour.x,  low_colour.y,  low_colour.z,  low_colour.w },
//                 {                   1,             0,        size.x,        size.y }
//             };

//             vbuffer[2] = {
//                 {    position.x, position.y + size.y,             0,          bits },
//                 { high_colour.x,       high_colour.y, high_colour.z, high_colour.w },
//                 {  low_colour.x,        low_colour.y,  low_colour.z,  low_colour.w },
//                 {             0,                   1,        size.x,        size.y }
//             };

//             vbuffer[3] = {
//                 { position.x + size.x, position.y + size.y,             0,          bits },
//                 {       high_colour.x,       high_colour.y, high_colour.z, high_colour.w },
//                 {        low_colour.x,        low_colour.y,  low_colour.z,  low_colour.w },
//                 {                   1,                   1,        size.x,        size.y }
//             };

//             return 1;
//         });
// }

// void rgk::makeText(Primitive& primitive, const std::string& text, FVec4 colour, Atlas atlas)
// { makeText(primitive, text.data(), colour, { 0, 0, 0, 0 }, TextFormat(), atlas); }

// void rgk::makeText(Primitive& primitive, const std::string& text, FVec4 colour, TextFormat format,
//     Atlas atlas)
// { makeText(primitive, text.data(), colour, { 0, 0, 0, 0 }, format, atlas); }

// void rgk::makeText(Primitive& primitive, const std::string& text, FVec4 foreground, FVec4 background,
//     TextFormat format, Atlas atlas)
// { makeText(primitive, text.data(), foreground, background, format, atlas); }

// void rgk::makeText(Primitive& primitive, const char* text, FVec4 foreground, FVec4 background,
//     TextFormat format, Atlas atlas)
// {
//     RGK_CHECK(!primitive, "uninitialised rgk::Primitive passed to generator constructor")

//     primitive->setGenerator(
//         [chars = std::string(text), foreground, background, format, atlas](Texture& texture,
//             Vertex* vbuffer, FVec2 position, FVec2 size) -> size_t
//         {
//             texture = atlas.texture;

//             if (!vbuffer) return chars.size();

//             const FVec2 glyph_size     = FVec2(atlas.element_size);
//             const FVec2 grid_frac      = FVec2(atlas.grid_pitch) / FVec2(texture->getSize());
//             const FVec2 glyph_frac     = glyph_size / FVec2(texture->getSize());
//             const FVec2 glyph_off      = FVec2(atlas.element_offset) / FVec2(texture->getSize());
//             const int atlas_tiles_wide = atlas.texture->getSize().x / atlas.grid_pitch.x;
//             const FVec2 char_size      = glyph_size * (format.font_size / glyph_size.y);

//             std::vector<std::pair<size_t, size_t>> lines_indices;

//             {
//                 size_t line_start  = 0;
//                 size_t line_length = 0;
//                 float line_width   = 0.0f;
//                 for (size_t i = 0; i < chars.size(); ++i)
//                 {
//                     if (chars[i] == '\n')
//                     {
//                         lines_indices.emplace_back(line_start, line_length);
//                         line_start  = i + 1;
//                         line_length = 0;
//                         line_width  = 0.0f;
//                         continue;
//                     }

//                     ++line_length;
//                     line_width += char_size.x + format.char_spacing;

//                     if ((format.flags & TEXT_FLAGS_WRAP) && ((line_width + char_size.x) > size.x))
//                     {
//                         lines_indices.emplace_back(line_start, line_length);
//                         line_start = i + 1;

//                         line_length = 0;
//                         line_width  = 0.0f;
//                         continue;
//                     }
//                 }
//                 if (line_start < chars.size() &&
//                     std::min(line_start + line_length, chars.size()) - line_start > 0)
//                     lines_indices.emplace_back(line_start,
//                         std::min(line_start + line_length, chars.size()) - line_start);
//             }

//             uint32_t flags = 0b10; // bottom bit reserved for indicating slicebox mode
//             if (format.flags & TEXT_FLAGS_UNDERLINE) flags |= 0b00100;
//             if (format.flags & TEXT_FLAGS_STRIKETHROUGH) flags |= 0b01000;
//             // use a higher layer value for bold atlas
//             if (format.flags & TEXT_FLAGS_BOLD) flags += (1 << 5);
//             float fflags = static_cast<float>(flags);

//             size_t vert_index   = 0;
//             FVec2 char_top_left = position;
//             for (const auto& line : lines_indices)
//             {
//                 char_top_left.x = position.x;
//                 float length    = (static_cast<float>(line.second) * (char_size.x + format.char_spacing))
//                 -
//                                   format.char_spacing;
//                 switch (format.align)
//                 {
//                 case ALIGN_LEFT:   char_top_left.x += 0.0f; break;
//                 case ALIGN_CENTER: char_top_left.x += std::floor((size.x - length) / 2.0f); break;
//                 case ALIGN_RIGHT:  char_top_left.x += std::floor(size.x - length); break;
//                 default:           RGK_CHECK(true, "invalid rgk::Align enum value")
//                 }

//                 for (size_t i = line.first; i < line.first + line.second; ++i)
//                 {
//                     const char c      = chars[i];
//                     const FVec2 uv_tl = FVec2{ grid_frac.x * (c % atlas_tiles_wide),
//                         grid_frac.y * (c / atlas_tiles_wide) } +
//                                         glyph_off;
//                     const FVec2 uv_br = uv_tl + glyph_frac;
//                     const FVec2 skew = { (format.flags & TEXT_FLAGS_ITALIC) ? std::round(char_size.x
//                     / 2.0f)
//                                                                             : 0.0f,
//                         0.0f };

//                     const FVec2 tl = char_top_left + skew;
//                     const FVec2 tr = char_top_left + FVec2{ char_size.x, 0 } + skew;
//                     const FVec2 bl = char_top_left + FVec2{ 0, char_size.y };
//                     const FVec2 br = char_top_left + char_size;

//                     // using the quad size field for the localised uv coordinate
//                     vbuffer[vert_index++] = {
//                         {         tl.x,         tl.y,            0,       fflags },
//                         { foreground.x, foreground.y, foreground.z, foreground.w },
//                         { background.x, background.y, background.z, background.w },
//                         {      uv_tl.x,      uv_tl.y,            0,            0 }
//                     };

//                     vbuffer[vert_index++] = {
//                         {         tr.x,         tr.y,            0,       fflags },
//                         { foreground.x, foreground.y, foreground.z, foreground.w },
//                         { background.x, background.y, background.z, background.w },
//                         {      uv_br.x,      uv_tl.y,            1,            0 }
//                     };

//                     vbuffer[vert_index++] = {
//                         {         bl.x,         bl.y,            0,       fflags },
//                         { foreground.x, foreground.y, foreground.z, foreground.w },
//                         { background.x, background.y, background.z, background.w },
//                         {      uv_tl.x,      uv_br.y,            0,            1 }
//                     };

//                     vbuffer[vert_index++] = {
//                         {         br.x,         br.y,            0,       fflags },
//                         { foreground.x, foreground.y, foreground.z, foreground.w },
//                         { background.x, background.y, background.z, background.w },
//                         {      uv_br.x,      uv_br.y,            1,            1 }
//                     };

//                     char_top_left.x += char_size.x + format.line_spacing;
//                 }

//                 char_top_left.y += char_size.y + format.line_spacing;
//             }

//             return chars.size();
//         });
// }

// void rgk::makeIcon(Primitive& primitive, size_t icon_index, Atlas atlas, uint32_t layer)
// { makeIcon(primitive, icon_index, { 1, 1, 1, 1 }, { 0, 0, 0, 0 }, atlas, layer); }

// void rgk::makeIcon(Primitive& primitive, size_t icon_index, FVec4 tint, Atlas atlas, uint32_t layer)
// { makeIcon(primitive, icon_index, tint, { 0, 0, 0, 0 }, atlas, layer); }

// void rgk::makeIcon(Primitive& primitive, size_t icon_index, FVec4 high_colour, FVec4 low_colour,
//     Atlas atlas, uint32_t layer)
// {
//     RGK_CHECK(!primitive, "uninitialised rgk::Primitive passed to generator constructor")

//     const FVec2 grid_frac = FVec2(atlas.grid_pitch) / FVec2(atlas.texture->getSize());
//     const int width       = atlas.texture->getSize().x / atlas.grid_pitch.x;
//     FVec2 uv_min          = grid_frac * FVec2{ static_cast<float>(static_cast<int>(icon_index) % width),
//         static_cast<float>(static_cast<int>(icon_index) / width) };
//     uv_min += FVec2(atlas.element_offset) / FVec2(atlas.texture->getSize());
//     const FVec2 uv_max = uv_min + (FVec2(atlas.element_size) / FVec2(atlas.texture->getSize()));

//     makeIcon(primitive, uv_min, uv_max, high_colour, low_colour, atlas.texture, layer);
// }

// void rgk::makeIcon(Primitive& primitive, FVec2 uv_min, FVec2 uv_max, FVec4 tint, Texture atlas,
//     uint32_t layer)
// { makeIcon(primitive, uv_min, uv_max, tint, { 0, 0, 0, 0 }, atlas, layer); }

// void rgk::makeIcon(Primitive& primitive, FVec2 uv_min, FVec2 uv_max, FVec4 high_colour, FVec4 low_colour,
//     Texture atlas, uint32_t layer)
// {
//     RGK_CHECK(!primitive, "uninitialised rgk::Primitive passed to generator constructor")

//     primitive->setGenerator(
//         [uv_min, uv_max, high_colour, low_colour, atlas, layer](rgk::Texture& texture, rgk::Vertex*
//         vbuffer,
//             rgk::FVec2 position, rgk::FVec2 size) -> size_t
//         {
//             texture = atlas;

//             if (!vbuffer) return 1;

//             const float fflags = static_cast<float>(layer << 5);

//             vbuffer[0] = {
//                 {    position.x,    position.y,             0,        fflags },
//                 { high_colour.x, high_colour.y, high_colour.z, high_colour.w },
//                 {  low_colour.x,  low_colour.y,  low_colour.z,  low_colour.w },
//                 {      uv_min.x,      uv_min.y,        size.x,        size.y }
//             };

//             vbuffer[1] = {
//                 { position.x + size.x,    position.y,             0,        fflags },
//                 {       high_colour.x, high_colour.y, high_colour.z, high_colour.w },
//                 {        low_colour.x,  low_colour.y,  low_colour.z,  low_colour.w },
//                 {            uv_max.x,      uv_min.y,        size.x,        size.y }
//             };

//             vbuffer[2] = {
//                 {    position.x, position.y + size.y,             0,        fflags },
//                 { high_colour.x,       high_colour.y, high_colour.z, high_colour.w },
//                 {  low_colour.x,        low_colour.y,  low_colour.z,  low_colour.w },
//                 {      uv_min.x,            uv_max.y,        size.x,        size.y }
//             };

//             vbuffer[3] = {
//                 { position.x + size.x, position.y + size.y,             0,        fflags },
//                 {       high_colour.x,       high_colour.y, high_colour.z, high_colour.w },
//                 {        low_colour.x,        low_colour.y,  low_colour.z,  low_colour.w },
//                 {            uv_max.x,            uv_max.y,        size.x,        size.y }
//             };

//             return 1;
//         });
// }

// void rgk::makeLine(Primitive& primitive, FVec2 start_point, FVec2 end_point, FVec4 colour, float
// thickness)
// {
//     RGK_CHECK(!primitive, "uninitialised rgk::Primitive passed to generator constructor")

//     primitive->setGenerator(
//         [start_point, end_point, colour, thickness](rgk::Texture& texture, rgk::Vertex* vbuffer,
//             rgk::FVec2 position, rgk::FVec2 size) -> size_t
//         {
//             if (!vbuffer) return 1;

//             FVec2 direction = (end_point - start_point).normalise();
//             float cos_a     = direction.x;
//             float sin_a     = direction.y;
//             float cps       = cos_a + sin_a;
//             float cms       = cos_a - sin_a;
//             float smc       = -cms;
//             float radius    = thickness / 2;

//             float bits   = static_cast<float>(((BORDERS_VERTICAL) << 1) | 1);
//             float length = (FVec2{ start_point.x - (radius * cms), start_point.y - (radius * cps) } -
//                             FVec2{ end_point.x + (radius * cps), end_point.y + (radius * smc) })
//                                .length();

//             vbuffer[0] = {
//                 { start_point.x - (radius * cms), start_point.y - (radius * cps),        0,          0 },
//                 {                       colour.x,                       colour.y, colour.z,   colour.w },
//                 {                       colour.x,                       colour.y, colour.z,   colour.w },
//                 {                              0,                              0,   length, radius * 2 }
//             };

//             vbuffer[1] = {
//                 { end_point.x + (radius * cps), end_point.y + (radius * smc),        0,       bits },
//                 {                     colour.x,                     colour.y, colour.z,   colour.w },
//                 {                     colour.x,                     colour.y, colour.z,   colour.w },
//                 {                            1,                            0,   length, radius * 2 }
//             };

//             vbuffer[2] = {
//                 { start_point.x - (radius * cps), start_point.y - (radius * smc),        0,       bits },
//                 {                       colour.x,                       colour.y, colour.z,   colour.w },
//                 {                       colour.x,                       colour.y, colour.z,   colour.w },
//                 {                              0,                              1,   length, radius * 2 }
//             };

//             vbuffer[3] = {
//                 { end_point.x + (radius * cms), end_point.y + (radius * cps),        0,       bits },
//                 {                     colour.x,                     colour.y, colour.z,   colour.w },
//                 {                     colour.x,                     colour.y, colour.z,   colour.w },
//                 {                            1,                            1,   length, radius * 2 }
//             };

//             return 1;
//         });
// }

// void rgk::makeImage(Primitive& primitive, Texture texture)
// { makeImage(primitive, { 1, 1, 1, 1 }, texture); }

// void rgk::makeImage(Primitive& primitive, FVec4 tint, Texture texture)
// {
//     RGK_CHECK(!primitive, "uninitialised rgk::Primitive passed to generator constructor")

//     primitive->setGenerator(
//         [tint, texture](rgk::Texture& tex, rgk::Vertex* vbuffer, rgk::FVec2 pos, rgk::FVec2 sz) -> size_t
//         {
//             tex = texture;

//             if (!vbuffer) return 1;

//             vbuffer[0] = {
//                 {  pos.x,  pos.y,      0,      0 },
//                 { tint.x, tint.y, tint.z, tint.w },
//                 {      0,      0,      0,      0 },
//                 {      0,      0,   sz.x,   sz.y }
//             };

//             vbuffer[1] = {
//                 { pos.x + sz.x,  pos.y,      0,      0 },
//                 {       tint.x, tint.y, tint.z, tint.w },
//                 {            0,      0,      0,      0 },
//                 {            1,      0,   sz.x,   sz.y }
//             };

//             vbuffer[2] = {
//                 {  pos.x, pos.y + sz.y,      0,      0 },
//                 { tint.x,       tint.y, tint.z, tint.w },
//                 {      0,            0,      0,      0 },
//                 {      0,            1,   sz.x,   sz.y }
//             };

//             vbuffer[3] = {
//                 { pos.x + sz.x, pos.y + sz.y,      0,      0 },
//                 {       tint.x,       tint.y, tint.z, tint.w },
//                 {            0,            0,      0,      0 },
//                 {            1,            1,   sz.x,   sz.y }
//             };

//             return 1;
//         });
// }

///< @endcond
