#include "graphics.hpp"

#include "context.hpp"

#include <algorithm>
#include <glad.h>
#include <stdexcept>

using namespace rgk;

extern const char* default_vertex_shader;
extern const char* unified_fragment_shader;

Graphics_t::~Graphics_t()
{
    glDeleteProgram(unified_shader);
    glDeleteFramebuffers(1, &framebuffer_object);
}

void Graphics_t::setClearColour(FVec3 new_colour) { clear_colour = new_colour; }

Primitive Graphics_t::createPrimitive()
{
    Primitive_t* ptr = new Primitive_t(this);
    allocated_primitives.push_back(ptr);
    return std::shared_ptr<Primitive_t>(ptr);
}

Texture Graphics_t::createTexture() { return std::shared_ptr<Texture_t>(new Texture_t()); }

Mesh Graphics_t::createMesh() { return std::shared_ptr<Mesh_t>(new Mesh_t()); }

void Graphics_t::render()
{
    IVec2 window_size = owner.lock()->getSize();
    bool transparent  = owner.lock()->hasTransparentFramebuffer();

    // viewport and clear
    glViewport(0, 0, window_size.x, window_size.y);
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer_object);
    glBindTexture(GL_TEXTURE_2D, colour_buffer);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, window_size.x, window_size.y, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0);
    glBindTexture(GL_TEXTURE_2D, complexity_buffer);
    glTexImage2D(complexity_buffer, 0, GL_R16, window_size.x, window_size.y, 0, GL_R16, GL_UNSIGNED_BYTE, 0);
    // TODO: resize framebuffer if needed

    glClearBufferfv(GL_COLOR)
    glClearColor(clear_colour.x, clear_colour.y, clear_colour.z, transparent ? 0.0f : 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    // TODO: per-buffer blending (additive for the second one)
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_MULTISAMPLE);
    glDisable(GL_DEPTH_TEST);

    // bind shader and uniforms
    glUseProgram(unified_shader);
    const float world_to_clip[16] = { 2.0f / window_size.x, 0, 0, 0, 0, -2.0f / window_size.y, 0, 0, 0, 0,
        -2.0f, 0, -1, 1, -1, 1 };
    glUniformMatrix4fv(glGetUniformLocation(unified_shader, "world_to_clip"), 1, GL_FALSE,
        (float*)&world_to_clip);
    glUniform1i(glGetUniformLocation(unified_shader, "atlas"), 0);

    // sort primitives according to ordering index
    std::sort(allocated_primitives.begin(), allocated_primitives.end(),
        [](Primitive_t* a, Primitive_t* b) -> bool { return (a->ordering_index < b->ordering_index); });

    // query required geometry, ensure vertex buffer
    size_t total_quads = 0;
    for (Primitive_t* p : allocated_primitives)
    {
        Texture t;
        total_quads += p->generateGeometry(t, nullptr);
    }
    geometry.resize((((total_quads * 4) / 64) + 1) * 64);

    // generate geometry, enumerate draw requests, upload mesh
    struct DrawInstruction
    {
        Texture texture;
        size_t quad_start;
        size_t quad_count;
    };
    std::vector<DrawInstruction> draws;
    size_t quad_start = 0;
    for (Primitive_t* p : allocated_primitives)
    {
        Texture texture   = colour_test_texture;
        size_t quad_count = p->generateGeometry(texture, geometry.data() + (quad_start * 4));
        draws.emplace_back(texture, quad_start, quad_count);
        quad_start += quad_count;
    }
    if (!mesh) mesh = createMesh();
    mesh->upload(geometry);

    // TODO: merge/batch neighbouring draw calls

    // execute draw calls
    for (const auto& draw : draws)
    {
        draw.texture->bind(0);
        mesh->draw(draw.quad_start, draw.quad_count);
    }

    primitive_index_marker = 0;
}

Graphics Graphics_t::create(std::weak_ptr<Context_t> context)
{ return std::shared_ptr<Graphics_t>(new Graphics_t(context)); }

Graphics_t::Graphics_t(std::weak_ptr<Context_t> context)
{
    owner = context;
    {
        unsigned int v_shader  = glCreateShader(GL_VERTEX_SHADER);
        const char* sources[1] = { default_vertex_shader };
        glShaderSource(v_shader, 1, sources, nullptr);
        glCompileShader(v_shader);
        int status;
        glGetShaderiv(v_shader, GL_COMPILE_STATUS, &status);
        if (!status)
        {
            std::string error;
            error.resize(512);
            glGetShaderInfoLog(v_shader, static_cast<int>(error.size()), nullptr,
                const_cast<char*>(error.data()));
            throw std::runtime_error("vertex shader error: " + error);
        }

        unsigned int f_shader = glCreateShader(GL_FRAGMENT_SHADER);
        sources[0]            = unified_fragment_shader;
        glShaderSource(f_shader, 1, sources, nullptr);
        glCompileShader(f_shader);
        glGetShaderiv(f_shader, GL_COMPILE_STATUS, &status);
        if (!status)
        {
            std::string error;
            error.resize(512);
            glGetShaderInfoLog(f_shader, static_cast<int>(error.size()), nullptr,
                const_cast<char*>(error.data()));
            throw std::runtime_error("fragment shader error: " + error);
        }

        unified_shader = glCreateProgram();
        glAttachShader(unified_shader, v_shader);
        glAttachShader(unified_shader, f_shader);
        glLinkProgram(unified_shader);
        glGetProgramiv(unified_shader, GL_LINK_STATUS, &status);
        if (!status)
        {
            std::string error;
            error.resize(512);
            glGetProgramInfoLog(unified_shader, static_cast<int>(error.size()), nullptr,
                const_cast<char*>(error.data()));
            throw std::runtime_error("shader program error: " + error);
        }
        glDeleteShader(v_shader);
        glDeleteShader(f_shader);
    }

    {
        glGenFramebuffers(1, &framebuffer_object);
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer_object);

        glGenTextures(1, &colour_buffer);
        glBindTexture(GL_TEXTURE_2D, colour_buffer);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, colour_buffer, 0);

        glGenTextures(1, &complexity_buffer);
        glBindTexture(GL_TEXTURE_2D, complexity_buffer);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, 1, 1, 0, GL_R, GL_UNSIGNED_INT, 0);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, complexity_buffer, 0);
    }

    colour_test_texture                            = createTexture();
    static constexpr uint8_t test_texture_data[16] = { 0, 0, 0, 255, 255, 0, 0, 255, 0, 255, 0, 255, 255,
        255, 0, 255 };
    colour_test_texture->upload(test_texture_data, 2, 2);
}

const char* default_vertex_shader = R"(
#version 330 core

layout (location = 0) in vec4 in_position_and_flags;
layout (location = 1) in vec4 in_colour_foreground;
layout (location = 2) in vec4 in_colour_background;
layout (location = 3) in vec4 in_uv_and_size;

out vec2 position;
flat out uint flags;
out vec4 colour_foreground;
out vec4 colour_background;
out vec2 uv_coordinate;
out vec2 quad_size;

uniform mat4 world_to_clip;

void main()
{
    position = in_position_and_flags.xy;
    flags = uint(in_position_and_flags.w);
    colour_foreground = in_colour_foreground;
    colour_background = in_colour_background;
    uv_coordinate = in_uv_and_size.xy;
    quad_size = ivec2(in_uv_and_size.zw);
    gl_Position = world_to_clip * vec4(in_position_and_flags.xyz, 1.0f);
}
)";

const char* unified_fragment_shader = R"(
#version 330 core

in vec2 position;
flat in uint flags;
in vec4 colour_foreground;
in vec4 colour_background;
in vec2 uv_coordinate;
in vec2 quad_size;

out vec4 frag_colour;
out vec4 frag_count;

uniform sampler2D atlas;

vec2 nineSliceUV(vec2 uv, vec2 atlas_size, bool top_border, bool bottom_border, bool left_border, bool right_border)
{
    vec2 pixels_one_third = atlas_size / 3.0f;
    vec2 pixels_two_third = pixels_one_third * 2.0f;
    vec2 pixel_coord = uv * quad_size;

    // figure out which region of the atlas we should be drawing
    int region_x = 0;
    int region_y = 0;
    if      (pixel_coord.x < pixels_one_third.x)               region_x = 0;
    else if (quad_size.x - pixel_coord.x < pixels_one_third.x) region_x = 2;
    else                                                       region_x = 1;

    if      (pixel_coord.y < pixels_one_third.y)               region_y = 0;
    else if (quad_size.y - pixel_coord.y < pixels_one_third.y) region_y = 2;
    else                                                       region_y = 1;

    // apply border toggles
    if      (region_x == 0 && !left_border)   region_x = 1;
    else if (region_x == 2 && !right_border)  region_x = 1;
    if      (region_y == 0 && !top_border)    region_y = 1;
    else if (region_y == 2 && !bottom_border) region_y = 1;
    
    // figure out our UV within the quadrant
    vec2 new_uv;
    switch (region_x)
    {
        case 0: new_uv.x = min(pixel_coord.x, pixels_one_third.x); break;
        case 1: new_uv.x = pixels_one_third.x + mod(pixel_coord.x, pixels_one_third.x); break;
        case 2: new_uv.x = max((pixel_coord.x - quad_size.x) + atlas_size.x, pixels_two_third.x); break;
    }
    switch (region_y)
    {
        case 0: new_uv.y = min(pixel_coord.y, pixels_one_third.y); break;
        case 1: new_uv.y = pixels_one_third.y + mod(pixel_coord.y, pixels_one_third.y); break;
        case 2: new_uv.y = max((pixel_coord.y - quad_size.y) + atlas_size.y, pixels_two_third.y); break;
    }
    new_uv = new_uv / atlas_size;

    return new_uv;
}

void main()
{
    // if flag is set, nine-slice
    vec2 uv = uv_coordinate;
    if (bool(flags & 1u))
    {
        uv = nineSliceUV(uv, textureSize(atlas, 0), bool(flags & 2u), bool(flags & 4u), bool(flags & 8u), bool(flags & 16u));
    }

    // sample the colour from the texture or atlas
    vec4 sampled_colour = texture(atlas, uv);

    // if flag is set, text mode
    if (!bool(flags & 1u) && bool(flags & 2u))
    {
        vec2 local_uv = quad_size;
        if (bool(flags & 8u) && (local_uv.y > 0.94) && (local_uv.y < 0.99))
        {
            sampled_colour = vec4(1.0f, 1.0f, 1.0f, 1.0f);
        }
        if (bool(flags & 16u) && (local_uv.y > 0.48) && (local_uv.y < 0.52))
        {
            sampled_colour = vec4(1.0f, 1.0f, 1.0f, 1.0f);
        }
        sampled_colour *= sampled_colour.a;
    }
    
    // apply colours - allows us to blend between colours, or multiply them as a tint, or do nothing at all
    vec4 final_colour = (sampled_colour * colour_foreground) + ((vec4(1.0f, 1.0f, 1.0f, 1.0f) - sampled_colour) * colour_background);
    
    // alpha clip
    if (final_colour.a < 0.1f)
        discard;
    
    frag_colour = final_colour;
    frag_count = vec4(1.0f,0.0f,0.0f,0.0f);
}
)";