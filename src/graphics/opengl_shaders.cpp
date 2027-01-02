#include "embedded_data.hpp"

#if RAIL_ENABLE_GRAPHICS
#if !RAIL_VULKAN_BACKEND

const char* rail::vertex_shader = R"(
#version 300 es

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
    quad_size = vec2(in_uv_and_size.zw);
    gl_Position = world_to_clip * vec4(in_position_and_flags.xy, (in_position_and_flags.z + 1.0f) / (max_layer + 1.0f), 1.0f);
}
)";

const char* rail::fragment_shader = R"(
#version 300 es

in mediump vec2 position;
flat in uint flags;
in mediump vec4 colour_foreground;
in mediump vec4 colour_background;
in mediump vec2 uv_coordinate;
in mediump vec2 quad_size;

out mediump vec4 frag_colour;

const mediump mat4 dither_matrix = mat4(
vec4(0.0f, 8.0f, 2.0f, 10.0f),
vec4(12.0f, 4.0f, 14.0f, 6.0f),
vec4(3.0f, 11.0f, 1.0f, 9.0f),
vec4(15.0f, 7.0f, 13.0f, 5.0f));

uniform mediump sampler2DArray atlas;
uniform int use_dithering;
uniform int debug_mode;

mediump vec2 nineSliceUV(mediump vec2 uv, mediump vec2 atlas_size, bool top_border, bool bottom_border, bool left_border, bool right_border)
{
    mediump vec2 pixels_one_third = atlas_size / 3.0f;
    mediump vec2 pixels_two_third = pixels_one_third * 2.0f;
    mediump vec2 pixel_coord = uv * quad_size;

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
    mediump vec2 new_uv;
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
    highp vec3 uv = vec3(uv_coordinate, float(flags >> 5));
    if (bool(flags & 1u))
    {
        uv.xy = nineSliceUV(uv.xy, vec2(textureSize(atlas, 0).xy), bool(flags & 2u), bool(flags & 4u), bool(flags & 8u), bool(flags & 16u));
    }

    // sample the colour from the texture or atlas
    mediump vec4 sampled_colour = texture(atlas, uv);

    // if flag is set, text mode
    if (!bool(flags & 1u) && bool(flags & 2u))
    {
        mediump vec2 local_uv = quad_size;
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
    mediump vec4 final_colour = (sampled_colour * colour_foreground) + ((vec4(1.0f, 1.0f, 1.0f, 1.0f) - sampled_colour) * colour_background);
    
    // alpha clip
    if (use_dithering > 0)
    {
        mediump float dither_value = dither_matrix[int(position.x) % 4][int(position.y) % 4];
        dither_value += 0.0f * 7.0f;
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
        frag_colour = pow(vec4(0.1f, 0.02f, 0.004f, 1.0f), vec4(2.2f));
    }
    else
    {
        frag_colour = final_colour;
    }
}
)";

#endif
#endif
