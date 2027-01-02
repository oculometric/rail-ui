#include "graphics.hpp"

using namespace rail;

#if RAIL_ENABLE_GRAPHICS

///< @cond

static size_t sliceGenerator(GVertex* vbuffer, const GDrawData& data)
{
    if (!vbuffer) return 1;

    const FVec2& position       = data.position;
    const FVec2& size           = data.size;
    const FVec4& col_a          = data.blend_max_colour;
    const FVec4& col_b          = data.blend_min_colour;
    const GBorder& border_flags = data.getBorderFlags();
    const uint16_t& layer       = data.getSimpleAtlas().base_layer;

    uint32_t ibits = 1;                                // slice enable flag
    ibits |= static_cast<uint32_t>(border_flags) << 1; // border flags
    ibits |= static_cast<uint32_t>(layer) << 5;        // layer
    float bits = static_cast<float>(ibits);

    vbuffer[0] = {
        { position, { 0, bits } }, // position, 0, bits
        col_a, // high colour
        col_b, // low colour
        { { 0, 0 },        size }  // uv, size
    };

    vbuffer[1] = {
        { position + FVec2{ size.x, 0 }, { 0, bits } }, // position, 0, bits
        col_a, // high colour
        col_b, // low colour
        {                      { 1, 0 },        size }  // uv, size
    };

    vbuffer[2] = {
        { position + FVec2{ 0, size.y }, { 0, bits } }, // position, 0, bits
        col_a, // high colour
        col_b, // low colour
        {                      { 0, 1 },        size }  // uv, size
    };

    vbuffer[3] = {
        { position + size, { 0, bits } }, // position, 0, bits
        col_a, // high colour
        col_b, // low colour
        {        { 1, 1 },        size }  // uv, size
    };

    return 1;
}

static void cutTextIntoLines(const std::string& chars,
    std::vector<std::tuple<size_t, size_t, float, float>>& lines_indices,
    FVec2 (*size_query_func)(char, const void*), const void* payload_data, const GTextFormat& format,
    const FVec2& size)
{
    size_t line_start  = 0;
    size_t line_length = 0;
    float line_width   = 0.0f;
    float line_height  = 0.0f;
    for (size_t i = 0; i < chars.size(); ++i)
    {
        if (chars[i] == '\n')
        {
            lines_indices.emplace_back(line_start, line_length, line_width, line_height);
            line_start  = i + 1;
            line_length = 0;
            line_width  = 0.0f;
            line_height = 0.0f;
            continue;
        }

        ++line_length;
        const FVec2 char_size = size_query_func(chars[i], payload_data);
        if (char_size.y > line_height) line_height = char_size.y;
        line_width += char_size.x + format.char_spacing;

        if ((format.flags & TEXT_FLAG_WRAP) && ((line_width + char_size.x) > size.x))
        {
            lines_indices.emplace_back(line_start, line_length, line_width - format.char_spacing,
                line_height);
            line_start = i + 1;

            line_length = 0;
            line_width  = 0.0f;
            line_height = 0.0f;
            continue;
        }
    }
    if (line_start < chars.size() && std::min(line_start + line_length, chars.size()) - line_start > 0)
        lines_indices.emplace_back(line_start,
            std::min(line_start + line_length, chars.size()) - line_start, line_width - format.char_spacing,
            line_height);
}

static void generateTextQuads(const std::string& chars,
    const std::vector<std::tuple<size_t, size_t, float, float>>& lines_indices,
    FVec2 (*size_query_func)(char, const void*), const void* size_payload_data,
    FVec4 (*uv_query_func)(char, const void*), const void* uv_payload_data, const GTextFormat& format,
    const FVec2& position, const FVec2& size, const FVec4& foreground, const FVec4& background,
    GVertex* vbuffer)
{
    uint32_t ibits = 0b10; // bottom bit reserved for indicating slicebox mode
    if (format.flags & TEXT_FLAG_UNDERLINE) ibits |= 0b00100;
    if (format.flags & TEXT_FLAG_STRIKETHROUGH) ibits |= 0b01000;
    // use a higher layer value for bold atlas
    if (format.flags & TEXT_FLAG_BOLD) ibits |= (1 << 5);
    const float bits = static_cast<float>(ibits);

    size_t vert_index   = 0;
    FVec2 char_top_left = position;
    for (const auto& line : lines_indices)
    {
        char_top_left.x    = position.x;
        const float length = std::get<2>(line);
        switch (format.align)
        {
        case ALIGN_LEFT:   char_top_left.x += 0.0f; break;
        case ALIGN_CENTER: char_top_left.x += std::floor((size.x - length) / 2.0f); break;
        case ALIGN_RIGHT:  char_top_left.x += std::floor(size.x - length); break;
        default:           RAIL_CHECK(true, "invalid rail::GAlign enum value")
        }

        for (size_t i = std::get<0>(line); i < std::get<0>(line) + std::get<1>(line); ++i)
        {
            const char c          = chars[i];
            const FVec4 uv        = uv_query_func(c, uv_payload_data);
            const FVec2 char_size = size_query_func(c, size_payload_data);
            const FVec2 skew = { (format.flags & TEXT_FLAG_ITALIC) ? std::round(char_size.x / 2.0f) : 0.0f,
                0.0f };

            const FVec2 tl = char_top_left + skew;
            const FVec2 tr = char_top_left + FVec2{ char_size.x, 0 } + skew;
            const FVec2 bl = char_top_left + FVec2{ 0, char_size.y };
            const FVec2 br = char_top_left + char_size;

            // using the quad size field for the localised uv coordinate
            vbuffer[vert_index++] = {
                { tl, { 0, bits } },
                { foreground },
                { background },
                { uv.xy(), { 0, 0 } }
            };

            vbuffer[vert_index++] = {
                { tr, { 0, bits } },
                { foreground },
                { background },
                { uv.zy(), { 1, 0 } }
            };

            vbuffer[vert_index++] = {
                { bl, { 0, bits } },
                { foreground },
                { background },
                { uv.xw(), { 0, 1 } }
            };

            vbuffer[vert_index++] = {
                { br, { 0, bits } },
                { foreground },
                { background },
                { uv.zw(), { 1, 1 } }
            };

            char_top_left.x += char_size.x + format.line_spacing;
        }

        char_top_left.y += std::get<3>(line) + format.line_spacing;
    }
}

static size_t textGeneratorGridAtlas(GVertex* vbuffer, const GDrawData& data)
{
    const std::string& chars = data.getText();

    if (!vbuffer) return chars.size();

    const GAtlasGrid& atlas   = data.getGridAtlas();
    const GTexture& texture   = atlas.texture.texture;
    const GTextFormat& format = data.getTextFormat();
    const FVec2& position     = data.position;
    const FVec2& size         = data.size;
    const FVec4& foreground   = data.blend_max_colour;
    const FVec4& background   = data.blend_min_colour;

    const FVec2 glyph_size = FVec2(atlas.element_size);
    struct GridPrecomputeData
    {
        FVec2 grid_frac;
        FVec2 glyph_frac;
        FVec2 glyph_off;
        int atlas_tiles_wide;
    };
    const GridPrecomputeData precomputed_data = {
        FVec2(atlas.grid_pitch) / FVec2(texture->getSize()),
        glyph_size / FVec2(texture->getSize()),
        FVec2(atlas.element_offset) / FVec2(texture->getSize()),
        texture->getSize().x / atlas.grid_pitch.x,
    };

    const FVec2 char_size = glyph_size * (format.font_size / glyph_size.y);

    const auto size_query_func = [](char c, const void* d) -> FVec2
    { return *reinterpret_cast<const FVec2*>(d); };

    const auto uv_query_func = [](char c, const void* d) -> FVec4
    {
        const GridPrecomputeData* p = reinterpret_cast<const GridPrecomputeData*>(d);
        const FVec2 uv_tl           = FVec2{ p->grid_frac.x * static_cast<float>(c % p->atlas_tiles_wide),
            p->grid_frac.y * static_cast<float>(c / p->atlas_tiles_wide) } +
                                      p->glyph_off;
        const FVec2 uv_br           = uv_tl + p->glyph_frac;
        return { uv_tl, uv_br };
    };

    std::vector<std::tuple<size_t, size_t, float, float>> lines_indices;
    cutTextIntoLines(chars, lines_indices, size_query_func, reinterpret_cast<const void*>(&char_size),
        format, size);
    generateTextQuads(chars, lines_indices, size_query_func, reinterpret_cast<const void*>(&char_size),
        uv_query_func, reinterpret_cast<const void*>(&precomputed_data), format, position, size, foreground,
        background, vbuffer);

    return chars.size();
}

static size_t textGeneratorCustomAtlas(GVertex* vbuffer, const GDrawData& data)
{
    const std::string& chars = data.getText();

    if (!vbuffer) return chars.size();

    const GAtlasFreeform atlas = data.getCustomAtlas();
    const GTextFormat& format  = data.getTextFormat();
    const FVec2& position      = data.position;
    const FVec2& size          = data.size;
    const FVec4& foreground    = data.blend_max_colour;
    const FVec4& background    = data.blend_min_colour;

    const auto size_query_func = [](char c, const void* d) -> FVec2
    { return reinterpret_cast<const GAtlasFreeform*>(d)->rects[static_cast<size_t>(c)].second; };

    const auto uv_query_func = [](char c, const void* d) -> FVec4
    {
        const GAtlasFreeform& a     = *reinterpret_cast<const GAtlasFreeform*>(d);
        const auto rect             = a.rects[static_cast<size_t>(c)];
        const FVec2 element_padding = a.element_padding;
        const FVec2 uv_tl           = rect.first + (element_padding / 2.0f);
        const FVec2 uv_br           = uv_tl + rect.second - element_padding;
        return { uv_tl, uv_br };
    };

    std::vector<std::tuple<size_t, size_t, float, float>> lines_indices;
    cutTextIntoLines(chars, lines_indices, size_query_func, reinterpret_cast<const void*>(&atlas), format,
        size);
    generateTextQuads(chars, lines_indices, size_query_func, reinterpret_cast<const void*>(&atlas),
        uv_query_func, reinterpret_cast<const void*>(&atlas), format, position, size, foreground,
        background, vbuffer);

    return chars.size();
}

static size_t iconGeneratorGridAtlas(GVertex* vbuffer, const GDrawData& data)
{
    if (!vbuffer) return 1;

    const GAtlasGrid& atlas    = data.getGridAtlas();
    const GTexture& texture    = atlas.texture.texture;
    const uint16_t& icon_index = data.getIconIndex();
    const FVec2& position      = data.position;
    const FVec2& size          = data.size;
    const FVec4& high_colour   = data.blend_max_colour;
    const FVec4& low_colour    = data.blend_min_colour;
    const uint16_t& layer      = atlas.texture.base_layer;

    const FVec2 grid_frac = FVec2(atlas.grid_pitch) / FVec2(texture->getSize());
    const int width       = texture->getSize().x / atlas.grid_pitch.x;
    FVec2 uv_min          = grid_frac * FVec2{ static_cast<float>(static_cast<int>(icon_index) % width),
        static_cast<float>(static_cast<int>(icon_index) / width) };
    uv_min += FVec2(atlas.element_offset) / FVec2(texture->getSize());
    const FVec2 uv_max = uv_min + (FVec2(atlas.element_size) / FVec2(texture->getSize()));

    uint32_t ibits   = static_cast<uint32_t>(layer) << 5;
    const float bits = static_cast<float>(ibits);

    vbuffer[0] = {
        { position, { 0, bits } },
        { high_colour },
        { low_colour },
        { uv_min, size }
    };

    vbuffer[1] = {
        { position + FVec2{ size.x, 0 }, { 0, bits } },
        { high_colour },
        { low_colour },
        { { uv_max.x, uv_min.y }, size }
    };

    vbuffer[2] = {
        { position + FVec2{ 0, size.y }, { 0, bits } },
        { high_colour },
        { low_colour },
        { { uv_min.x, uv_max.y }, size }
    };

    vbuffer[3] = {
        { position + size, { 0, bits } },
        { high_colour },
        { low_colour },
        { uv_max, size }
    };

    return 1;
}

static size_t iconGeneratorCustomAtlas(GVertex* vbuffer, const GDrawData& data)
{
    if (!vbuffer) return 1;

    const GAtlasFreeform& atlas = data.getCustomAtlas();
    const GTexture& texture     = atlas.texture.texture;
    const uint16_t& icon_index  = data.getIconIndex();
    const FVec2& position       = data.position;
    const FVec2& size           = data.size;
    const FVec4& high_colour    = data.blend_max_colour;
    const FVec4& low_colour     = data.blend_min_colour;
    const uint16_t& layer       = atlas.texture.base_layer;

    const FVec2 rect_position = atlas.rects[icon_index].first / FVec2(texture->getSize());
    const FVec2 rect_size     = atlas.rects[icon_index].second / FVec2(texture->getSize());
    const FVec2 element_offset =
        (static_cast<FVec2>(atlas.element_padding) / FVec2(texture->getSize())) / 2.0f;
    const FVec2 uv_min = rect_position + element_offset;
    const FVec2 uv_max = rect_position + rect_size - element_offset;

    uint32_t ibits   = static_cast<uint32_t>(layer) << 5;
    const float bits = static_cast<float>(ibits);

    vbuffer[0] = {
        { position, { 0, bits } },
        { high_colour },
        { low_colour },
        { uv_min, size }
    };

    vbuffer[1] = {
        { position + FVec2{ size.x, 0 }, { 0, bits } },
        { high_colour },
        { low_colour },
        { { uv_max.x, uv_min.y }, size }
    };

    vbuffer[2] = {
        { position + FVec2{ 0, size.y }, { 0, bits } },
        { high_colour },
        { low_colour },
        { { uv_min.x, uv_max.y }, size }
    };

    vbuffer[3] = {
        { position + size, { 0, bits } },
        { high_colour },
        { low_colour },
        { uv_max, size }
    };

    return 1;
}

static size_t lineGenerator(GVertex* vbuffer, const GDrawData& data)
{
    if (!vbuffer) return 1;

    const FVec4& colour      = data.blend_max_colour;
    const float& thickness   = data.getLineThickness();
    const FVec2& start_point = data.position;
    const FVec2& end_point   = start_point + data.size;

    const FVec2 direction = (end_point - start_point).normal();
    const float cos_a     = direction.x;
    const float sin_a     = direction.y;
    const float cps       = cos_a + sin_a;
    const float cms       = cos_a - sin_a;
    const float smc       = -cms;
    const float radius    = thickness / 2;

    uint32_t ibits = 1;
    ibits |= static_cast<uint32_t>(BORDER_VERTICAL) << 1;
    const float bits = static_cast<float>(ibits);
    const FVec2 p1   = { start_point.x - (radius * cms), start_point.y - (radius * cps) };
    const FVec2 p2   = { end_point.x + (radius * cps), end_point.y + (radius * smc) };
    const FVec2 p3   = { start_point.x - (radius * cps), start_point.y - (radius * smc) };
    const FVec2 p4   = { end_point.x + (radius * cms), end_point.y + (radius * cps) };
    const FVec2 size = { (p1 - p2).length(), radius * 2 };

    vbuffer[0] = {
        { p1, { 0, bits } },
        { colour },
        { colour },
        { { 0, 0 }, size }
    };

    vbuffer[1] = {
        { p2, { 0, bits } },
        { colour },
        { colour },
        { { 1, 0 }, size }
    };

    vbuffer[2] = {
        { p3, { 0, bits } },
        { colour },
        { colour },
        { { 0, 1 }, size }
    };

    vbuffer[3] = {
        { p4, { 0, bits } },
        { colour },
        { colour },
        { { 1, 1 }, size }
    };

    return 1;
}

static size_t imageGenerator(GVertex* vbuffer, const GDrawData& data)
{
    if (!vbuffer) return 1;

    const FVec2& position = data.position;
    const FVec2& size     = data.size;
    const FVec4& col_a    = data.blend_max_colour;
    const FVec4& col_b    = data.blend_min_colour;

    vbuffer[0] = {
        { position, { 0, 0 } },
        { col_a },
        { col_b },
        { { 0, 0 }, size }
    };

    vbuffer[1] = {
        { position + FVec2{ size.x, 0 }, { 0, 0 } },
        { col_a },
        { col_b },
        { { 1, 0 }, size }
    };

    vbuffer[2] = {
        { position + FVec2{ 0, size.y }, { 0, 0 } },
        { col_a },
        { col_b },
        { { 0, 1 }, size }
    };

    vbuffer[3] = {
        { position + size, { 0, 0 } },
        { col_a },
        { col_b },
        { { 1, 1 }, size }
    };

    return 1;
}

///< @endcond

#endif

void GPrimitive_t::makeSlicebox(GBorder borders, const GAtlasSimple& atlas)
{
#if RAIL_ENABLE_GRAPHICS
    data.getBorderFlags() = borders;
    data.getSimpleAtlas() = atlas;
    setParamsChangedFlag();
    setGenerator(sliceGenerator);
#endif
}

void GPrimitive_t::makeSlicebox(FVec4 high_colour, FVec4 low_colour, GBorder borders,
    const GAtlasSimple& atlas)
{
#if RAIL_ENABLE_GRAPHICS
    setBlend(high_colour, low_colour);
    makeSlicebox(borders, atlas);
#endif
}

void GPrimitive_t::makeText(const std::string& text, const GTextFormat& format, const GAtlasGrid& atlas)
{
#if RAIL_ENABLE_GRAPHICS
    data.getText()       = text;
    data.getTextFormat() = format;
    data.getGridAtlas()  = atlas;
    setParamsChangedFlag();
    setGenerator(textGeneratorGridAtlas);
#endif
}

void GPrimitive_t::makeText(FVec4 foreground, FVec4 background, const std::string& text,
    const GTextFormat& format, const GAtlasGrid& atlas)
{
#if RAIL_ENABLE_GRAPHICS
    setBlend(foreground, background);
    makeText(text, format, atlas);
#endif
}

void GPrimitive_t::makeText(const std::string& text, const GTextFormat& format, const GAtlasFreeform& atlas)
{
#if RAIL_ENABLE_GRAPHICS
    data.getText()        = text;
    data.getTextFormat()  = format;
    data.getCustomAtlas() = atlas;
    setParamsChangedFlag();
    setGenerator(textGeneratorCustomAtlas);
#endif
}

void GPrimitive_t::makeText(FVec4 foreground, FVec4 background, const std::string& text,
    const GTextFormat& format, const GAtlasFreeform& atlas)
{
#if RAIL_ENABLE_GRAPHICS
    setBlend(foreground, background);
    makeText(text, format, atlas);
#endif
}

void GPrimitive_t::makeIcon(uint16_t icon_index, const GAtlasGrid& atlas)
{
#if RAIL_ENABLE_GRAPHICS
    data.getIconIndex() = icon_index;
    data.getGridAtlas() = atlas;
    setParamsChangedFlag();
    setGenerator(iconGeneratorGridAtlas);
#endif
}

void GPrimitive_t::makeIcon(FVec4 high_colour, FVec4 low_colour, uint16_t icon_index,
    const GAtlasGrid& atlas)
{
#if RAIL_ENABLE_GRAPHICS
    setBlend(high_colour, low_colour);
    makeIcon(icon_index, atlas);
#endif
}

void GPrimitive_t::makeIcon(uint16_t icon_index, const GAtlasFreeform& atlas)
{
#if RAIL_ENABLE_GRAPHICS
    data.getIconIndex()   = icon_index;
    data.getCustomAtlas() = atlas;
    setParamsChangedFlag();
    setGenerator(iconGeneratorCustomAtlas);
#endif
}

void GPrimitive_t::makeIcon(FVec4 high_colour, FVec4 low_colour, uint16_t icon_index,
    const GAtlasFreeform& atlas)
{
#if RAIL_ENABLE_GRAPHICS
    setBlend(high_colour, low_colour);
    makeIcon(icon_index, atlas);
#endif
}

void GPrimitive_t::makeLine(float thickness)
{
#if RAIL_ENABLE_GRAPHICS
    data.getLineThickness() = thickness;
    setParamsChangedFlag();
    setGenerator(lineGenerator);
#endif
}

void GPrimitive_t::makeLine(FVec2 start_point, FVec2 end_point, FVec4 colour, float thickness)
{
#if RAIL_ENABLE_GRAPHICS
    setBlend(colour, { 0, 0, 0, 0 });
    setRect(start_point.min(end_point), (end_point - start_point).abs());
    makeLine(thickness);
#endif
}

void GPrimitive_t::makeImage(const GAtlasSimple& texture)
{
#if RAIL_ENABLE_GRAPHICS
    data.getSimpleAtlas() = texture;
    setParamsChangedFlag();
    setGenerator(imageGenerator);
#endif
}

void GPrimitive_t::makeImage(FVec4 tint, const GAtlasSimple& texture)
{
#if RAIL_ENABLE_GRAPHICS
    setBlend(tint, { 0, 0, 0, 0 });
    makeImage(texture);
#endif
}
