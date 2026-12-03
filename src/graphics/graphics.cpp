#include "graphics.hpp"

#include "context.hpp"
#include "metrics.hpp"

#include <algorithm>
#if RGK_VULKAN_BACKEND
#include <vulkan/vulkan.h>
#else
#include <glad.h>
#endif

using namespace rgk;

extern const char* default_vertex_shader;
extern const char* unified_fragment_shader;

#define ENABLE_FRONT_TO_BACK_FOR_OPAQUES 1

Graphics_t::~Graphics_t()
{
#if RGK_VULKAN_BACKEND
    // TODO: destruct graphics
#else
    glDeleteProgram(unified_shader);
    glDeleteQueries(1, &query_id);
#endif
}

void Graphics_t::setClearColour(FVec3 new_colour) { clear_colour = new_colour; }

void Graphics_t::setShowComplexityView(bool show_complexity_view)
{ debug_complexity = show_complexity_view; }

void Graphics_t::setEnablePixelPerfect(bool enable_pixel_perfect)
{
    pixel_perfect           = enable_pixel_perfect;
    global_requires_rebuild = true;
}

Primitive Graphics_t::createPrimitive()
{
    Primitive prim = std::shared_ptr<Primitive_t>(new Primitive_t(weak_self));
    allocated_primitives.push_back(prim);
    return prim;
}

Texture Graphics_t::createTexture() { return std::shared_ptr<Texture_t>(new Texture_t()); }

QuadMesh Graphics_t::createMesh() { return std::shared_ptr<QuadMesh_t>(new QuadMesh_t()); }

Texture Graphics_t::getDefaultSliceAtlas() const { return default_slice_atlas; }

GridAtlas Graphics_t::getDefaultFontAtlas() const
{
    return {
        { default_font_atlas,  0 },
        {                 10, 18 },
        {                  8, 16 },
        {                  1,  1 }
    };
}

Texture Graphics_t::getDefaultIconAtlas() const { return default_icon_atlas; }

Texture Graphics_t::getBlendTexture() const { return blend_texture; }

void Graphics_t::render()
{
    IVec2 window_size = owner.lock()->getSize();
    bool transparent  = owner.lock()->hasTransparentFramebuffer();

    float world_to_clip[16] = { 2.0f / window_size.x, 0, 0, 0, 0, -2.0f / window_size.y, 0, 0, 0, 0, -2.0f,
        0, -1, 1, 1, 1 };

    owner.lock()->getMetrics()->timer(METRIC_TIME_PRIMITIVE_SORTING, false);

    // if the mesh is invalid, of course it needs an upload
    const bool global_rebuild = !mesh || global_requires_rebuild;
    global_requires_rebuild   = false;
    bool buffer_needs_upload  = global_rebuild;

    // first, check if any primitives have their order changed, and track the affected range (new
    // ordering index, old ordering index)
    size_t minimum_order_modified_index = 0;
    size_t current_index                = 0;
    // if we are flagged as requiring a full rebuild, don't bother though
    if (!global_rebuild)
    {
        minimum_order_modified_index = allocated_primitives.size();
        for (const auto& prim : allocated_primitives)
        {
            RGK_CHECK(prim.expired(), "rgk::Primitive is invalid at draw time, this should never happen")
            if (prim.lock()->getModificationFlags() & PRIMITIVE_MODIFIED_ORDER)
            {
                minimum_order_modified_index = std::min(minimum_order_modified_index, current_index);
                minimum_order_modified_index =
                    std::min(minimum_order_modified_index, prim.lock()->ordering_index);
                buffer_needs_upload = true;
            }
            ++current_index;
        }
    }

    // now sort ONLY the range from the first order-modified primitive up to the end of the list, so that
    // primitives before the ones whos order has changed are unaffected
    std::sort(allocated_primitives.begin() + static_cast<long>(minimum_order_modified_index),
        allocated_primitives.end(), [](std::weak_ptr<Primitive_t> a, std::weak_ptr<Primitive_t> b) -> bool
        { return (a.lock()->ordering_index < b.lock()->ordering_index); });

    owner.lock()->getMetrics()->timer(METRIC_TIME_PRIMITIVE_SORTING, true);
    owner.lock()->getMetrics()->timer(METRIC_TIME_GEOMETRY_ASSEMBLING, false);

    // now go through the primitives again, and count how much geometry is required for each. we also track
    // the minimum indexed primitive who's size has changed, and the first modified overall for faster
    // traversal (we will have to re-generate everything after the size-changed index in the buffer). ensure
    // the vertex buffer is big enough
    size_t total_quads         = 0;
    size_t first_modified_prim = 0;
    current_index              = 0;
    for (std::weak_ptr<Primitive_t> p : allocated_primitives)
    {
        Texture t;
        size_t quads = p.lock()->generateGeometry(t, nullptr, 0, false);
        if (!global_rebuild)
        {
            if ((p.lock()->getModificationFlags() & PRIMITIVE_MODIFIED_QUAD_COUNT) &&
                current_index <= minimum_order_modified_index)
            {
                minimum_order_modified_index = current_index;
                buffer_needs_upload          = true;
            }
            if ((p.lock()->getModificationFlags() &
                    (PRIMITIVE_MODIFIED_IN_PLACE | PRIMITIVE_MODIFIED_QUAD_COUNT)) &&
                current_index <= first_modified_prim)
            {
                first_modified_prim = current_index;
                buffer_needs_upload = true;
            }
        }
        total_quads += quads;
        ++current_index;
    }
    geometry.resize((((total_quads * 4) / 64) + 1) * 64);

    // now go through and enumerate draw requests as well as updating the geometry. we only update geometry
    // for primitives which were modified, or which are after the minimum-resized-primitive index (as their
    // buffered quads are going to get trashed). other parts of the buffer before this are preserved
    struct DrawInstruction
    {
        Texture texture;
        uint32_t quad_start = 0;
        uint32_t quad_count = 0;
        bool is_opaque      = true;
    };
    std::vector<DrawInstruction> draws;
    size_t quad_start = 0;
    float z           = 0.0f;
    for (size_t i = 0; i < allocated_primitives.size(); ++i)
    {
        Texture texture = colour_test_texture;
        Primitive prim  = allocated_primitives[i].lock();
        const FVec2 primitive_bounds_min =
            (prim->transform_pointer ? (*prim->transform_pointer) : FVec2{ 0, 0 }) + prim->data.position;
        const FVec2 primitive_bounds_size = prim->data.size;
        const bool intersection_test      = doesIntersect(FVec2{ 0, 0 },
            FVec2{ static_cast<float>(window_size.x), static_cast<float>(window_size.y) },
            primitive_bounds_min, primitive_bounds_size);

        size_t quad_count;
        if (global_rebuild ||
            ((prim->getModificationFlags() & PRIMITIVE_MODIFIED_IN_PLACE) && intersection_test) ||
            i >= minimum_order_modified_index)
        {
            // if the primitive is modified and onscreen, OR it is required to refresh geometry due to
            // earlier modifications, update it and reset its modification flags
            prim->resetModificationFlags();
            buffer_needs_upload = true;
            quad_count =
                prim->generateGeometry(texture, geometry.data() + (quad_start * 4), z, pixel_perfect);
            owner.lock()->getMetrics()->counter(METRIC_COUNT_PRIMITIVES_RENDERED);
        }
        else if (prim->getModificationFlags() & PRIMITIVE_MODIFIED_IN_PLACE)
        {
            // if the primitive was only modified in place, but isn't onscreen, then we just keep its
            // modified-in-place flag set, and update it whenever it comes onscreen next
            prim->resetModificationFlags();
            prim->setParamsChangedFlag();
            quad_count = prim->generateGeometry(texture, nullptr, 0, false);
        }
        else
        {
            // otherwise just query the quad count
            quad_count = prim->generateGeometry(texture, nullptr, 0, false);
        }
#if ENABLE_FRONT_TO_BACK_FOR_OPAQUES
        z += 1.0f;
#endif
        bool draw_transparent = texture->getFlags() & TEXTURE_BLENDING_TRANSLUCENT;
        draw_transparent |=
            !((prim->data.blend_max_colour.w == 1.0f) || (prim->data.blend_max_colour.w == 0.0f));
        draw_transparent |=
            !((prim->data.blend_min_colour.w == 1.0f) || (prim->data.blend_min_colour.w == 0.0f));

        draws.emplace_back(texture, static_cast<uint32_t>(quad_start), static_cast<uint32_t>(quad_count),
            !draw_transparent);
        quad_start += quad_count;
        owner.lock()->getMetrics()->counter(METRIC_COUNT_PRIMITIVES_PROCESSED);
        if (intersection_test) owner.lock()->getMetrics()->counter(METRIC_COUNT_PRIMITIVES_ONSCREEN);
    }
    if (!mesh) mesh = createMesh();

    // then, if any flags were set at all (i.e. the buffer has been modified) upload it to the GPU
    if (buffer_needs_upload) mesh->upload(geometry);

    owner.lock()->getMetrics()->timer(METRIC_TIME_GEOMETRY_ASSEMBLING, true);

    owner.lock()->getMetrics()->timer(METRIC_TIME_DRAW_BATCHING, false);

    // merge/batch neighbouring draw calls
    for (auto it = draws.begin(); it != draws.end() - 1;)
    {
        if ((it->texture == (it + 1)->texture) && (it->quad_start + it->quad_count == (it + 1)->quad_start))
        {
            it->quad_count += (it + 1)->quad_count;
            it = draws.erase(it + 1);
            if (it == draws.end()) break;
        }
        else
            ++it;
    }

    struct SuperBatch
    {
        size_t start_index = 0;
        size_t end_index   = 0;
        bool opaque        = true;
    };

    std::vector<SuperBatch> super_batches;

#if ENABLE_FRONT_TO_BACK_FOR_OPAQUES
    SuperBatch current_batch;
    for (const auto& draw : draws)
    {
        if (draw.is_opaque != current_batch.opaque)
        {
            if (current_batch.end_index - current_batch.start_index > 0)
                super_batches.push_back(current_batch);
            current_batch.start_index = current_batch.end_index;
            current_batch.end_index   = current_batch.start_index + 1;
            current_batch.opaque      = draw.is_opaque;
        }
        else
        {
            ++current_batch.end_index;
        }
    }
    if (current_batch.end_index - current_batch.start_index > 0) super_batches.push_back(current_batch);
#else
    super_batches.emplace_back(0, draws.size(), false);
#endif

    owner.lock()->getMetrics()->timer(METRIC_TIME_DRAW_BATCHING, true);

#if RGK_VULKAN_BACKEND
    // TODO: drawing process for vulkan
#else
    // viewport and clear
    glBeginQuery(GL_TIME_ELAPSED, query_id);
    glViewport(0, 0, window_size.x, window_size.y);

    if (debug_complexity)
    {
        float clear2[4] = { 0, 0, 0, 0 };
        glClearBufferfv(GL_COLOR, 0, clear2);
        glBlendFunc(GL_ONE, GL_ONE);
        glUniform1i(glGetUniformLocation(unified_shader, "debug_mode"), 1);
    }
    else
    {
        float clear[4] = { clear_colour.x, clear_colour.y, clear_colour.z, transparent ? 0.0f : 1.0f };
        glClearBufferfv(GL_COLOR, 0, clear);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glUniform1i(glGetUniformLocation(unified_shader, "debug_mode"), 0);
    }

    glEnable(GL_BLEND);
    glEnable(GL_MULTISAMPLE);
#if ENABLE_FRONT_TO_BACK_FOR_OPAQUES
    glClearDepth(1.0);
    glClear(GL_DEPTH_BUFFER_BIT);
    glDepthFunc(GL_LESS);
#endif
    glDisable(GL_DEPTH_TEST);

    // bind shader and uniforms
    glUseProgram(unified_shader);
    glUniformMatrix4fv(glGetUniformLocation(unified_shader, "world_to_clip"), 1, GL_FALSE,
        reinterpret_cast<float*>(&world_to_clip));
    glUniform1i(glGetUniformLocation(unified_shader, "atlas"), 0);
    glUniform1f(glGetUniformLocation(unified_shader, "max_layer"), z);

    // execute draw calls
    for (const auto& batch : super_batches)
    {
#if ENABLE_FRONT_TO_BACK_FOR_OPAQUES
        if (batch.opaque)
        {
            // do front-to-back stencil tested rendering
            glUniform1i(glGetUniformLocation(unified_shader, "use_dithering"), 1);
            if (!debug_complexity) glDisable(GL_BLEND);
            glEnable(GL_DEPTH_TEST);
            glDepthFunc(GL_LESS);

            for (size_t i = batch.end_index; i > batch.start_index; --i)
            {
                const auto& draw = draws[i - 1];
                draw.texture->bind(0);
                mesh->draw(draw.quad_start, draw.quad_count);
            }
        }
        else
#endif
        {
            // do back-to-front blended rendering
            glUniform1i(glGetUniformLocation(unified_shader, "use_dithering"), 0);
            glEnable(GL_BLEND);
            glDisable(GL_DEPTH_TEST);

            for (size_t i = batch.start_index; i < batch.end_index; ++i)
            {
                const auto& draw = draws[i];
                draw.texture->bind(0);
                mesh->draw(draw.quad_start, draw.quad_count);
            }
        }
    }

    glEndQuery(GL_TIME_ELAPSED);
    GLint query_result;
    glQueryCounter(query_id, GL_TIME_ELAPSED);
    glGetQueryObjectiv(query_id, GL_QUERY_RESULT, &query_result);
    owner.lock()->getMetrics()->submitDrawTime(static_cast<float>(query_result) / 1000000.0f);
#endif

    owner.lock()->getMetrics()->counter(METRIC_COUNT_DRAWCALLS_SUBMITTED, draws.size());

    primitive_index_marker = 0;
}

Graphics Graphics_t::create(std::weak_ptr<Context_t> context)
{
    Graphics g   = std::shared_ptr<Graphics_t>(new Graphics_t(context));
    g->weak_self = g;
    return g;
}

extern const size_t atlas95_font_bitstream_length;
extern const size_t atlas95_font_unpacked_size;
extern const uint32_t atlas95_font_bitstream[];

extern const size_t atlas95_slices_grey_length;
extern const size_t atlas95_slices_alpha_length;
extern const size_t atlas95_slices_unpacked_size;
extern const uint32_t atlas95_slices_bitstream[];

extern const size_t blend_size;
extern const uint32_t blend_data[];

Graphics_t::Graphics_t(std::weak_ptr<Context_t> context)
{
    owner = context;
    
#if RGK_VULKAN_BACKEND
    // TODO: vulkan initialisation (load shader)
#else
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
            RGK_NEVER(true, "vertex shader compilation failed: " + error)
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
            RGK_NEVER(true, "fragment shader compilation failed: " + error)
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
            RGK_NEVER(true, "shader linkage failed: " + error)
        }
        glDeleteShader(v_shader);
        glDeleteShader(f_shader);
    }

    glGenQueries(1, &query_id);
#endif

    colour_test_texture                            = createTexture();
    static constexpr uint8_t test_texture_data[16] = { 0, 0, 0, 255, 255, 0, 0, 255, 0, 255, 0, 255, 255,
        255, 0, 255 };
    colour_test_texture->upload(test_texture_data, 2, 2);

    {
        default_slice_atlas  = createTexture();
        uint8_t* temp_buffer = new uint8_t[atlas95_slices_unpacked_size];
        greyscaleAlphaRLEDecompress(atlas95_slices_bitstream, atlas95_slices_grey_length,
            atlas95_slices_alpha_length, temp_buffer);
        default_slice_atlas->upload(temp_buffer, 48, 48, 4);
        default_slice_atlas->setBlending(false);
        delete[] temp_buffer;

        default_font_atlas = createTexture();
        temp_buffer        = new uint8_t[atlas95_font_unpacked_size];
        alphaBitstreamDecompress(atlas95_font_bitstream, atlas95_font_bitstream_length, temp_buffer);
        default_font_atlas->upload(temp_buffer, 320, 144, 1);
        default_font_atlas->setBlending(false);
        delete[] temp_buffer;

        blend_texture = createTexture();
        blend_texture->upload(reinterpret_cast<const uint8_t*>(blend_data), 64, 4, 1);
        blend_texture->setBlending(true);
    }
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

uniform float max_layer;
uniform mat4 world_to_clip;

void main()
{
    position = in_position_and_flags.xy;
    flags = uint(in_position_and_flags.w);
    colour_foreground = in_colour_foreground;
    colour_background = in_colour_background;
    uv_coordinate = in_uv_and_size.xy;
    quad_size = ivec2(in_uv_and_size.zw);
    gl_Position = world_to_clip * vec4(in_position_and_flags.xy, (in_position_and_flags.z + 1.0f) / (max_layer + 1.0f), 1.0f);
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

const mat4 dither_matrix = mat4(
vec4(0.0f, 8.0f, 2.0f, 10.0f),
vec4(12.0f, 4.0f, 14.0f, 6.0f),
vec4(3.0f, 11.0f, 1.0f, 9.0f),
vec4(15.0f, 7.0f, 13.0f, 5.0f));

uniform sampler2DArray atlas;
uniform int use_dithering;
uniform int debug_mode;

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
    vec3 uv = vec3(uv_coordinate, float(flags >> 5));
    if (bool(flags & 1u))
    {
        uv.xy = nineSliceUV(uv.xy, vec2(textureSize(atlas, 0).xy), bool(flags & 2u), bool(flags & 4u), bool(flags & 8u), bool(flags & 16u));
    }

    // sample the colour from the texture or atlas
    vec4 sampled_colour = texture(atlas, uv);

    // if flag is set, text mode
    if (!bool(flags & 1u) && bool(flags & 2u))
    {
        vec2 local_uv = quad_size;
        if (bool(flags & 4u) && (local_uv.y > 0.94) && (local_uv.y < 0.99))
        {
            sampled_colour = vec4(1.0f, 1.0f, 1.0f, 1.0f);
        }
        if (bool(flags & 8u) && (local_uv.y > 0.48) && (local_uv.y < 0.52))
        {
            sampled_colour = vec4(1.0f, 1.0f, 1.0f, 1.0f);
        }
        sampled_colour *= sampled_colour.a;
    }
    
    // apply colours - allows us to blend between colours, or multiply them as a tint, or do nothing at all
    vec4 final_colour = (sampled_colour * colour_foreground) + ((vec4(1.0f, 1.0f, 1.0f, 1.0f) - sampled_colour) * colour_background);
    
    // alpha clip
    if (use_dithering > 0)
    {
        float dither_value = dither_matrix[int(position.x) % 4][int(position.y) % 4];
        dither_value += float(gl_PrimitiveID) * 7.0f;
        dither_value = mod(dither_value, 16.0f);
        if (final_colour.a * 16.0f <= dither_value)
            discard;
        final_colour.a = 1.0f;
    }
    else
    {
        if (final_colour.a < 0.01f)
            discard;
    }
    
    if (debug_mode == 1)
    {
        frag_colour = vec4(0.1f, 0.02f, 0.004f, 1.0f);
    }
    else
    {
        frag_colour = final_colour;
    }
}
)";
