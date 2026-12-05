#version 450

layout(location = 0) in vec4 in_position_and_flags;
layout(location = 1) in vec4 in_colour_foreground;
layout(location = 2) in vec4 in_colour_background;
layout(location = 3) in vec4 in_uv_and_size;

struct Frag
{
    vec3 position;
    float flags;
    vec4 colour_foreground;
    vec4 colour_background;
    vec2 uv_coordinate;
    vec2 quad_size;
};
layout(location = 0) out Frag frag;

layout(set = 0, binding = 0) uniform ShaderParams
{
    float max_layer;
    mat4 world_to_clip;
    int use_dithering;
    int debug_mode;
};
layout(set = 0, binding = 1) uniform sampler2DArray atlas;

void main()
{
    frag.position = in_position_and_flags.xyz;
    frag.flags = in_position_and_flags.w;
    frag.colour_foreground = in_colour_foreground;
    frag.colour_background = in_colour_background;
    frag.uv_coordinate = in_uv_and_size.xy;
    frag.quad_size = ivec2(in_uv_and_size.zw);
    gl_Position = world_to_clip * vec4(in_position_and_flags.xy, (in_position_and_flags.z + 1.0f) / (max_layer + 1.0f), 1.0f);
}
