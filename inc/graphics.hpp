#pragma once

#include "rgk_fwd.hpp"
#include "vector.hpp"

#include <functional>
#include <string>
#include <vector>

namespace rgk
{

class Texture_t final
{
    friend class Graphics_t;

private:
    APIObject texture;
    IVec2 size;

public:
    Texture_t& operator=(const Texture_t&) = delete;
    Texture_t(const Texture_t&)            = delete;
    ~Texture_t();

    IVec2 getSize() const { return size; }
    void upload(const uint8_t* pixels, uint32_t width, uint32_t height);
    void bind(uint32_t slot);

private:
    Texture_t();
};

struct Vertex final
{
    FVec4 position_and_flags;
    FVec4 colour_foreground;
    FVec4 colour_background;
    FVec4 uv_and_size;
};

class Mesh_t final
{
    friend class Graphics_t;

private:
    APIObject vertex_array_object;
    APIObject vertex_buffer;
    APIObject index_buffer;
    int index_count;

public:
    Mesh_t& operator=(const Mesh_t&) = delete;
    Mesh_t(const Mesh_t&)            = delete;
    ~Mesh_t();

    void upload(const std::vector<Vertex>& vertices_as_quads);
    void draw(uint32_t first_element = 0, uint32_t num_elements = UINT32_MAX);

private:
    Mesh_t();
};

class Primitive_t final
{
    friend class Graphics_t;

public:
    // returns number of quads, caller optionally allows specifying a texture, if vbuffer is not null you
    // may assume it has size n*4, and you may write geometry
    using GeometryGenerator = std::function<size_t(Texture&, Vertex*, FVec2, FVec2)>;

public:
    FVec2 position = { 0, 0 };
    FVec2 size     = { 32, 32 };

private:
    Graphics_t* owner;
    size_t ordering_index;

    bool visible             = true;
    FVec2 clip_start         = { -1e10, -1e10 };
    FVec2 clip_end           = { 1e10, 1e10 };
    FVec2* transform_pointer = nullptr;
    GeometryGenerator geometry_generator;

public:
    Primitive_t& operator=(const Primitive_t&) = delete;
    Primitive_t(const Primitive_t&)            = delete;
    ~Primitive_t();

    void setVisible(bool is_visible);
    void setClippingRect(FVec2 clip_min, FVec2 clip_max);
    void clearClippingRect();
    void setTransform(FVec2* transform_ptr);
    void setGenerator(GeometryGenerator generator);
    void commitOrdering();

private:
    Primitive_t(Graphics_t* context);

    size_t generateGeometry(Texture& texture, Vertex* buffer) const;
};

enum BorderFlags : uint8_t
{
    BORDERS_ALL        = 0b1111,
    BORDERS_NONE       = 0b0000,
    BORDERS_TOP        = 0b0001,
    BORDERS_BOTTOM     = 0b0010,
    BORDERS_HORIZONTAL = 0b0011,
    BORDERS_LEFT       = 0b0100,
    BORDERS_RIGHT      = 0b1000,
    BORDERS_VERTICAL   = 0b1100,
};

inline BorderFlags operator|(BorderFlags a, BorderFlags b)
{ return static_cast<BorderFlags>(static_cast<uint8_t>(a) | static_cast<uint8_t>(b)); }

enum Align : uint8_t
{
    ALIGN_LEFT,
    ALIGN_CENTER,
    ALIGN_RIGHT
};

enum TextFlags : uint8_t
{
    TEXT_FLAGS_NONE          = 0b000000,
    TEXT_FLAGS_BOLD          = 0b000001,
    TEXT_FLAGS_ITALIC        = 0b000010,
    TEXT_FLAGS_UNDERLINE     = 0b000100,
    TEXT_FLAGS_STRIKETHROUGH = 0b001000,
    TEXT_FLAGS_WRAP          = 0b010000,
};

inline TextFlags operator|(TextFlags a, TextFlags b)
{ return static_cast<TextFlags>(static_cast<uint8_t>(a) | static_cast<uint8_t>(b)); }

struct TextFormat final
{
    float font_size    = 24.0f;
    Align align        = ALIGN_LEFT;
    TextFlags flags    = TEXT_FLAGS_NONE;
    float char_spacing = 1.0f;
    float line_spacing = 1.0f;
};

struct GridAtlasDesc final
{
    IVec2 grid_pitch;
    IVec2 element_size;
    IVec2 element_offset;
};

class Graphics_t final
{
    friend class Context_t;
    friend class Primitive_t;

private:
    std::weak_ptr<Context_t> owner;
    FVec3 clear_colour = { 0.8f, 0.8f, 0.8f };

    unsigned int unified_shader = 0;

    size_t primitive_index_marker = 0;
    std::vector<Primitive_t*> allocated_primitives;
    Texture colour_test_texture;
    std::vector<Vertex> geometry;
    Mesh mesh;

public:
    Graphics_t& operator=(const Graphics_t&) = delete;
    Graphics_t(const Graphics_t&)            = delete;
    ~Graphics_t();

    void setClearColour(FVec3 new_colour) { clear_colour = new_colour; }

    Primitive createPrimitive();
    Texture createTexture();
    Mesh createMesh();

    void makeSlicebox(Primitive& primitive, Texture atlas);
    void makeSlicebox(Primitive& primitive, FVec4 tint, Texture atlas);
    void makeSlicebox(Primitive& primitive, BorderFlags borders, Texture atlas);
    void makeSlicebox(Primitive& primitive, BorderFlags borders, FVec4 tint, Texture atlas);
    void makeSlicebox(Primitive& primitive, BorderFlags borders, FVec4 high_colour, FVec4 low_colour,
        Texture atlas);

    void makeText(Primitive& primitive, const std::string& text, FVec4 colour, Texture atlas,
        GridAtlasDesc atlas_desc);
    void makeText(Primitive& primitive, const std::string& text, FVec4 colour, TextFormat format,
        Texture atlas, GridAtlasDesc atlas_desc);
    void makeText(Primitive& primitive, const std::string& text, FVec4 foreground, FVec4 background,
        TextFormat format, Texture atlas, GridAtlasDesc atlas_desc);
    void makeText(Primitive& primitive, const char* text, FVec4 foreground, FVec4 background,
        TextFormat format, Texture atlas, GridAtlasDesc atlas_desc);

    void makeIcon(Primitive& primitive, size_t icon_index, Texture atlas, GridAtlasDesc atlas_desc);
    void makeIcon(Primitive& primitive, size_t icon_index, FVec4 tint, Texture atlas,
        GridAtlasDesc atlas_desc);
    void makeIcon(Primitive& primitive, size_t icon_index, FVec4 high_colour, FVec4 low_colour,
        Texture atlas, GridAtlasDesc atlas_desc);
    void makeIcon(Primitive& primitive, FVec2 uv_min, FVec2 uv_max, FVec4 tint, Texture atlas);
    void makeIcon(Primitive& primitive, FVec2 uv_min, FVec2 uv_max, FVec4 high_colour, FVec4 low_colour,
        Texture atlas);

    // TODO: line generator
    void makeLine(Primitive& primitive, FVec2 start_point, FVec2 end_point, FVec4 colour);
    void makeLine(Primitive& primitive, FVec2 start_point, FVec2 end_point, FVec4 colour, Texture atlas);

    void makeImage(Primitive& primitive, Texture texture);
    void makeImage(Primitive& primitive, FVec4 tint, Texture texture);

    void render();

private:
    static Graphics create(std::weak_ptr<Context_t> context)
    { return std::shared_ptr<Graphics_t>(new Graphics_t(context)); }
    Graphics_t(std::weak_ptr<Context_t> context);
};

} // namespace rgk