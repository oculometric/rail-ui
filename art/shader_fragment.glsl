#version 450

struct Frag
{
    vec3 position;
    float _flags;
    vec4 colour_foreground;
    vec4 colour_background;
    vec2 uv_coordinate;
    vec2 quad_size;
};
layout(location = 0) in Frag frag;

layout(location = 0) out vec4 frag_colour;

const mat4 dither_matrix = mat4(
vec4(0.0f, 8.0f, 2.0f, 10.0f),
vec4(12.0f, 4.0f, 14.0f, 6.0f),
vec4(3.0f, 11.0f, 1.0f, 9.0f),
vec4(15.0f, 7.0f, 13.0f, 5.0f));

layout(set = 0, binding = 0) uniform ShaderParams
{
    float max_layer;
    vec2 viewport_size;
    int use_dithering;
    int debug_mode;
};
layout(set = 0, binding = 1) uniform sampler2DArray atlas;

vec2 nineSliceUV(vec2 uv, vec2 atlas_size, bool top_border, bool bottom_border, bool left_border, bool right_border)
{
    vec2 pixels_one_third = atlas_size / 3.0f;
    vec2 pixels_two_third = pixels_one_third * 2.0f;
    vec2 pixel_coord = uv * frag.quad_size;

    // figure out which region of the atlas we should be drawing
    int region_x = 0;
    int region_y = 0;
    if      (pixel_coord.x < pixels_one_third.x)               region_x = 0;
    else if (frag.quad_size.x - pixel_coord.x < pixels_one_third.x) region_x = 2;
    else                                                       region_x = 1;

    if      (pixel_coord.y < pixels_one_third.y)               region_y = 0;
    else if (frag.quad_size.y - pixel_coord.y < pixels_one_third.y) region_y = 2;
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
        case 2: new_uv.x = max((pixel_coord.x - frag.quad_size.x) + atlas_size.x, pixels_two_third.x); break;
    }
    switch (region_y)
    {
        case 0: new_uv.y = min(pixel_coord.y, pixels_one_third.y); break;
        case 1: new_uv.y = pixels_one_third.y + mod(pixel_coord.y, pixels_one_third.y); break;
        case 2: new_uv.y = max((pixel_coord.y - frag.quad_size.y) + atlas_size.y, pixels_two_third.y); break;
    }
    new_uv = new_uv / atlas_size;

    return new_uv;
}

void main()
{
    uint flags = uint(frag._flags);
    // if flag is set, nine-slice
    vec3 uv = vec3(frag.uv_coordinate, float(flags >> 5));
    if (bool(flags & 1u))
    {
        uv.xy = nineSliceUV(uv.xy, vec2(textureSize(atlas, 0).xy), bool(flags & 2u), bool(flags & 4u), bool(flags & 8u), bool(flags & 16u));
    }

    // sample the colour from the texture or atlas
    vec4 sampled_colour = texture(atlas, uv);

    // if flag is set, text mode
    if (!bool(flags & 1u) && bool(flags & 2u))
    {
        vec2 local_uv = frag.quad_size;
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
    vec4 final_colour = (sampled_colour * frag.colour_foreground) + ((vec4(1.0f, 1.0f, 1.0f, 1.0f) - sampled_colour) * frag.colour_background);
    
    // alpha clip
    if (use_dithering > 0)
    {
        float dither_value = dither_matrix[int(frag.position.x) % 4][int(frag.position.y) % 4];
        dither_value += float(frag.position.z) * 7.0f;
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