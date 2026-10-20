#include "rendering.hpp"

#include <glad.h>

using namespace rgk;

Mesh_t::Mesh_t()
{
    {
        // create mesh object
        glGenVertexArrays(1, &vertex_array_object);
        glBindVertexArray(vertex_array_object);
        glGenBuffers(1, &vertex_buffer);
        glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer);
        glGenBuffers(1, &index_buffer);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, index_buffer);
    }

    {
        // initialise mesh layout
        glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, sizeof(Mesh_t::Vertex),
            reinterpret_cast<void*>((offsetof(Mesh_t::Vertex, position_and_flags))));
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(Mesh_t::Vertex),
            reinterpret_cast<void*>((offsetof(Mesh_t::Vertex, colour_foreground))));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(Mesh_t::Vertex),
            reinterpret_cast<void*>((offsetof(Mesh_t::Vertex, colour_background))));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(Mesh_t::Vertex),
            reinterpret_cast<void*>((offsetof(Mesh_t::Vertex, uv_and_size))));
        glEnableVertexAttribArray(3);
    }
}

Mesh_t::~Mesh_t()
{
    glDeleteVertexArrays(1, &vertex_array_object);
    glDeleteBuffers(1, &vertex_buffer);
    glDeleteBuffers(1, &index_buffer);
}

void Mesh_t::upload(const std::vector<Vertex>& vertices_as_quads)
{
    glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer);
    std::vector<unsigned int> indices((vertices_as_quads.size() * 6) / 4);
    for (size_t v = 0, i = 0; v < vertices_as_quads.size() / 4; ++v)
    {
        indices[i + 0] = (v * 4) + 0;
        indices[i + 1] = (v * 4) + 1;
        indices[i + 2] = (v * 4) + 3;
        indices[i + 3] = (v * 4) + 0;
        indices[i + 4] = (v * 4) + 3;
        indices[i + 5] = (v * 4) + 2;
        i += 6;
    }
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(sizeof(Vertex) * vertices_as_quads.size()),
        vertices_as_quads.data(), GL_DYNAMIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, index_buffer);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(sizeof(unsigned int) * indices.size()),
        indices.data(), GL_DYNAMIC_DRAW);

    index_count = static_cast<int>(indices.size());
}

void Mesh_t::draw(uint32_t first_element, uint32_t num_elements)
{
    glFrontFace(GL_CW);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDisable(GL_CULL_FACE);
    glBindVertexArray(vertex_array_object);
    glDrawElements(GL_TRIANGLES, (num_elements == UINT32_MAX) ? index_count : (num_elements * 6),
        GL_UNSIGNED_INT,
        (num_elements == UINT32_MAX) ? nullptr
                                     : reinterpret_cast<void*>(first_element * 6 * sizeof(unsigned int)));
}
