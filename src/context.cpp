#include "input.hpp"
#include "rendering.hpp"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <algorithm>
#include <glad.h>
#include <stdexcept>
#include <unordered_map>

using namespace rgk;

static std::unordered_map<GLFWwindow*, Context_t*> windows;

extern const char* default_vertex_shader;
extern const char* unified_fragment_shader;

void Context_t::keyFunction(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    // TODO: key function
    // ModifierKey modifiers = MODIFIER_NONE;
    // if (mods & GLFW_MOD_ALT) modifiers = modifiers | MODIFIER_ALT;
    // if (mods & GLFW_MOD_CAPS_LOCK) modifiers = modifiers | MODIFIER_CAPS;
    // if (mods & GLFW_MOD_CONTROL) modifiers = modifiers | MODIFIER_CTRL;
    // if (mods & GLFW_MOD_NUM_LOCK) modifiers = modifiers | MODIFIER_NUM;
    // if (mods & GLFW_MOD_SHIFT) modifiers = modifiers | MODIFIER_SHIFT;
    // if (mods & GLFW_MOD_SUPER) modifiers = modifiers | MODIFIER_SUPER;
    // if (action == GLFW_PRESS) modifiers = modifiers | MODIFIER_PRESSED;
    // if (action == GLFW_REPEAT) modifiers = modifiers | MODIFIER_HELD;
    // InputEvent result = { static_cast<InputButton>(key), modifiers, time(nullptr) };
    // windows[window]->key_events.insert({ result.key, result });
}

void Context_t::charFunction(GLFWwindow* window, unsigned int codepoint)
{
    // TODO: char function
    // windows[window]->char_events.push(codepoint);
}

void Context_t::mouseFunction(GLFWwindow* window, int button, int action, int mods)
{
    // TODO: mouse function
    // ModifierKey modifiers = MODIFIER_NONE;
    // if (mods & GLFW_MOD_ALT) modifiers = modifiers | MODIFIER_ALT;
    // if (mods & GLFW_MOD_CAPS_LOCK) modifiers = modifiers | MODIFIER_CAPS;
    // if (mods & GLFW_MOD_CONTROL) modifiers = modifiers | MODIFIER_CTRL;
    // if (mods & GLFW_MOD_NUM_LOCK) modifiers = modifiers | MODIFIER_NUM;
    // if (mods & GLFW_MOD_SHIFT) modifiers = modifiers | MODIFIER_SHIFT;
    // if (mods & GLFW_MOD_SUPER) modifiers = modifiers | MODIFIER_SUPER;
    // InputButton but;
    // switch (button)
    // {
    // case GLFW_MOUSE_BUTTON_LEFT:   but = MOUSE_LEFT; break;
    // case GLFW_MOUSE_BUTTON_RIGHT:  but = MOUSE_RIGHT; break;
    // case GLFW_MOUSE_BUTTON_MIDDLE: but = MOUSE_MIDDLE; break;
    // }

    // InputEvent result = { static_cast<InputButton>(but), action == GLFW_PRESS, action == GLFW_REPEAT,
    //     modifiers };
    // windows[window]->mouse_events.insert({ result.key, result });
}

void Context_t::scrollFunction(GLFWwindow* window, double xoffset, double yoffset)
{
    // TODO: scroll function
    // windows[window]->scroll_delta += static_cast<float>(yoffset);
}

void Context_t::present()
{
    // update window size
    glfwGetFramebufferSize(window, &window_size.x, &window_size.y);
    glfwMakeContextCurrent(window);

    // viewport and clear
    glViewport(0, 0, window_size.x, window_size.y);
    glClearColor(clear_colour.x, clear_colour.y, clear_colour.z, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    // set up rendering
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

    glfwSwapBuffers(window);

    primitive_index_marker = 0;
}

Context_t::Context_t()
{
    if (windows.empty())
    {
        // init GLFW
#if defined(_WIN32)
#else
        glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11);
#endif
        glfwInit();
    }

    {
        // create window
        glfwWindowHint(GLFW_CLIENT_API, GLFW_OPENGL_API);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
        glfwWindowHint(GLFW_SAMPLES, 4);
        window = glfwCreateWindow(1024, 1024, "unknown RGK context", nullptr, nullptr);
        glfwFocusWindow(window);
        glfwShowWindow(window);
        glfwMakeContextCurrent(window);
        glfwSwapInterval(0);

        // get size
        glfwGetFramebufferSize(window, &window_size.x, &window_size.y);

        // configure window input
        glfwSetInputMode(window, GLFW_LOCK_KEY_MODS, GLFW_TRUE);
        glfwSetKeyCallback(window, keyFunction);
        glfwSetCharCallback(window, charFunction);
        glfwSetMouseButtonCallback(window, mouseFunction);
        glfwSetScrollCallback(window, scrollFunction);

        // load cursors
        // TODO: load cursors
        // cursors[CURSOR_NORMAL]            = nullptr;
        // cursors[CURSOR_RESIZE_HORIZONTAL] = glfwCreateStandardCursor(GLFW_RESIZE_EW_CURSOR);
        // cursors[CURSOR_RESIZE_VERTICAL]   = glfwCreateStandardCursor(GLFW_RESIZE_NS_CURSOR);
        // cursors[CURSOR_RESIZE_TLBR]       = glfwCreateStandardCursor(GLFW_RESIZE_NWSE_CURSOR);
        // cursors[CURSOR_RESIZE_BLTR]       = glfwCreateStandardCursor(GLFW_RESIZE_NESW_CURSOR);
        // cursors[CURSOR_TEXT]              = glfwCreateStandardCursor(GLFW_IBEAM_CURSOR);
        // cursors[CURSOR_CROSSHAIR]         = glfwCreateStandardCursor(GLFW_CROSSHAIR_CURSOR);
        // cursors[CURSOR_HAND]              = glfwCreateStandardCursor(GLFW_POINTING_HAND_CURSOR);
        // cursors[CURSOR_BUSY]              = glfwCreateStandardCursor(GLFW_NOT_ALLOWED_CURSOR);

        // set icon
        // TODO: load an icon
        // if (icon.data != nullptr)
        // {
        //     GLFWimage image;
        //     int img_channels;
        //     image.pixels = stbi_load_from_memory(icon.data, static_cast<int>(icon.size), &image.width,
        //         &image.height, &img_channels, STBI_rgb_alpha);
        //     glfwSetWindowIcon(window, 1, &image);
        //     stbi_image_free(image.pixels);
        // }

        // insert into the window map for input redirection
        windows[window] = this;
    }

    {
        // initialise OpenGL
        glfwMakeContextCurrent(window);
        if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
            throw std::runtime_error("failed to initialize GLAD");
    }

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

    colour_test_texture                            = createTexture();
    static constexpr uint8_t test_texture_data[16] = { 0, 0, 0, 255, 255, 0, 0, 255, 0, 255, 0, 255, 255,
        255, 0, 255 };
    colour_test_texture->upload(test_texture_data, 2, 2);
}

Context_t::~Context_t()
{
    glDeleteProgram(unified_shader);

    glfwDestroyWindow(window);

    windows.erase(window);
    if (windows.empty()) glfwTerminate();
}

void Context_t::setTitle(const std::string& new_title) { glfwSetWindowTitle(window, new_title.c_str()); }

void Context_t::setSize(IVec2 new_size) { glfwSetWindowSize(window, new_size.x, new_size.y); }

Primitive Context_t::createPrimitive()
{
    Primitive_t* ptr = new Primitive_t(this);
    allocated_primitives.push_back(ptr);
    return std::shared_ptr<Primitive_t>(ptr);
}

Texture Context_t::createTexture() { return std::shared_ptr<Texture_t>(new Texture_t()); }

Mesh Context_t::createMesh() { return std::shared_ptr<Mesh_t>(new Mesh_t()); }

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
    if (bool(flags & 2u))
    {
        vec2 local_uv = quad_size;
        if (bool(flags & 8u) && (local_uv.y > 0.48f) && (local_uv.y < 0.52))
        {
            sampled_colour = vec4(1.0f, 1.0f, 1.0f, 1.0f);
        }
        if (bool(flags & 16u) && (local_uv.y > 0.94f) && (local_uv.y < 0.98))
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
}
)";