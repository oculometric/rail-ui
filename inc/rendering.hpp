#include "rgk_fwd.hpp"
#include "vector.hpp"

#include <functional>
#include <string>
#include <vector>

struct GLFWwindow;

namespace rgk
{

class Texture_t final
{
    friend class Context_t;

private:
    APIObject texture;

public:
    Texture_t& operator=(const Texture_t&) = delete;
    Texture_t(const Texture_t&)            = delete;
    ~Texture_t();

    void upload(const std::vector<uint8_t>& pixels, uint32_t width, uint32_t height);
    void bind(uint32_t slot);

private:
    Texture_t();
};

class Mesh_t final
{
    friend class Context_t;

public:
    struct Vertex
    {
        FVec4 position_and_flags;
        FVec4 colour_foreground;
        FVec4 colour_background;
        FVec4 uv_and_size;
    };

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
    friend class Context_t;

public:
    // returns number of quads, caller optionally allows specifying a texture, if vbuffer is not null you
    // may assume it has size n*4, and you may write geometry
    using GeometryGenerator = std::function<size_t(Texture&, Mesh_t::Vertex*, FVec2, FVec2)>;

public:
    FVec2 position = { 0, 0 };
    FVec2 size     = { 32, 32 };

private:
    Context_t* owner;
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
    Primitive_t(Context_t* context);

    size_t generateGeometry(Texture& texture, Mesh_t::Vertex* buffer) const;
};

class Context_t final
{
    friend class Primitive_t;

private:
    GLFWwindow* window = nullptr;
    IVec2 window_size  = { 0, 0 };
    FVec3 clear_colour = { 0.8f, 0.8f, 0.8f };

    unsigned int unified_shader = 0;

    size_t primitive_index_marker = 0;
    std::vector<Primitive_t*> allocated_primitives;
    Texture colour_test_texture;
    std::vector<Mesh_t::Vertex> geometry;
    Mesh mesh;

public:
    static Context create() { return std::shared_ptr<Context_t>(new Context_t()); }
    Context_t& operator=(const Context_t&) = delete;
    Context_t(const Context_t&)            = delete;
    ~Context_t();

    void setTitle(const std::string& new_title);
    void setSize(IVec2 new_size);
    IVec2 getSize() const { return window_size; }
    void setClearColour(FVec3 new_colour) { clear_colour = new_colour; }
    void setCursor(); // TODO:

    Primitive createPrimitive();
    Texture createTexture();
    Mesh createMesh();

    void present();

private:
    Context_t();

    static void keyFunction(GLFWwindow* window, int key, int scancode, int action, int mods);
    static void charFunction(GLFWwindow* window, unsigned int codepoint);
    static void mouseFunction(GLFWwindow* window, int button, int action, int mods);
    static void scrollFunction(GLFWwindow* window, double xoffset, double yoffset);
};

} // namespace rgk