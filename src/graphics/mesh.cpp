#include "graphics.hpp"

#include <cstring>
#if RAIL_ENABLE_GRAPHICS
#if RAIL_VULKAN_BACKEND
#include "vulkan_helper.hpp"

#include <vulkan/vulkan.h>
#define INDEX_TYPE uint16_t
#else
#include <glad.h>
#define INDEX_TYPE GLuint
#endif
#endif

using namespace rail;

GMesh_t::GMesh_t()
{
#if RAIL_ENABLE_GRAPHICS
#if RAIL_VULKAN_BACKEND
    index_count = 6;
    createBuffers();
#else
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
        glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, sizeof(GVertex),
            reinterpret_cast<void*>((offsetof(GVertex, position_and_flags))));
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(GVertex),
            reinterpret_cast<void*>((offsetof(GVertex, colour_foreground))));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(GVertex),
            reinterpret_cast<void*>((offsetof(GVertex, colour_background))));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(GVertex),
            reinterpret_cast<void*>((offsetof(GVertex, uv_and_size))));
        glEnableVertexAttribArray(3);
    }
#endif
#endif
}

GMesh_t::~GMesh_t()
{
#if RAIL_ENABLE_GRAPHICS
#if RAIL_VULKAN_BACKEND
    vkUnmapMemory(getDevice(), static_cast<VkDeviceMemory>(vk_vertex_buffer_memory));
    vkUnmapMemory(getDevice(), static_cast<VkDeviceMemory>(vk_index_buffer_memory));
    vkDestroyBuffer(getDevice(), static_cast<VkBuffer>(vk_vertex_buffer), nullptr);
    vkDestroyBuffer(getDevice(), static_cast<VkBuffer>(vk_index_buffer), nullptr);
#else
    glDeleteVertexArrays(1, &vertex_array_object);
    glDeleteBuffers(1, &vertex_buffer);
    glDeleteBuffers(1, &index_buffer);
#endif
#endif
}

void GMesh_t::upload(const std::vector<GVertex>& vertices_as_quads)
{
#if RAIL_ENABLE_GRAPHICS
    std::vector<INDEX_TYPE> indices((vertices_as_quads.size() * 6) / 4);
    for (size_t v = 0, i = 0; v < vertices_as_quads.size() / 4; ++v)
    {
        indices[i + 0] = static_cast<INDEX_TYPE>((v * 4) + 0);
        indices[i + 1] = static_cast<INDEX_TYPE>((v * 4) + 1);
        indices[i + 2] = static_cast<INDEX_TYPE>((v * 4) + 3);
        indices[i + 3] = static_cast<INDEX_TYPE>((v * 4) + 0);
        indices[i + 4] = static_cast<INDEX_TYPE>((v * 4) + 3);
        indices[i + 5] = static_cast<INDEX_TYPE>((v * 4) + 2);
        i += 6;
    }

#if RAIL_VULKAN_BACKEND
    if (static_cast<size_t>(index_count) != indices.size())
    {
        vkDeviceWaitIdle(getDevice());
        vkUnmapMemory(getDevice(), static_cast<VkDeviceMemory>(vk_vertex_buffer_memory));
        vkUnmapMemory(getDevice(), static_cast<VkDeviceMemory>(vk_index_buffer_memory));
        vkDestroyBuffer(getDevice(), static_cast<VkBuffer>(vk_vertex_buffer), nullptr);
        vkDestroyBuffer(getDevice(), static_cast<VkBuffer>(vk_index_buffer), nullptr);
        index_count = static_cast<int>(indices.size());

        createBuffers();
    }
    memcpy(vertex_buffer_mapped, vertices_as_quads.data(), sizeof(GVertex) * vertices_as_quads.size());
    memcpy(index_buffer_mapped, indices.data(), sizeof(INDEX_TYPE) * indices.size());
#else
    glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(sizeof(GVertex) * vertices_as_quads.size()),
        vertices_as_quads.data(), GL_DYNAMIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, index_buffer);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(sizeof(GLuint) * indices.size()),
        indices.data(), GL_DYNAMIC_DRAW);
    index_count = static_cast<int>(indices.size());
#endif
#endif
}

#if !RAIL_VULKAN_BACKEND
void GMesh_t::draw(uint32_t first_element, uint32_t num_elements)
{
#if RAIL_ENABLE_GRAPHICS
    glBindVertexArray(vertex_array_object);
    glFrontFace(GL_CW);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDisable(GL_CULL_FACE);
    glDrawElements(GL_TRIANGLES,
        (num_elements == UINT32_MAX) ? index_count : static_cast<GLsizei>(num_elements * 6),
        GL_UNSIGNED_INT,
        (num_elements == UINT32_MAX) ? nullptr
                                     : reinterpret_cast<void*>(first_element * 6 * sizeof(GLuint)));
#endif
}
#endif

#if RAIL_VULKAN_BACKEND
void GMesh_t::createBuffers()
{
#if RAIL_ENABLE_GRAPHICS
    VkBufferCreateInfo buffer_create_info{};
    buffer_create_info.sType       = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    buffer_create_info.size        = ((static_cast<uint32_t>(index_count) * 4) / 6) * sizeof(GVertex);
    buffer_create_info.usage       = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
    buffer_create_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    CHECK_RESULT(vkCreateBuffer,
        (getDevice(), &buffer_create_info, nullptr, reinterpret_cast<VkBuffer*>(&vk_vertex_buffer)))
    VkMemoryRequirements memory_requirements;
    vkGetBufferMemoryRequirements(getDevice(), static_cast<VkBuffer>(vk_vertex_buffer),
        &memory_requirements);
    VkMemoryAllocateInfo allocate_info{};
    allocate_info.sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocate_info.allocationSize  = memory_requirements.size;
    allocate_info.memoryTypeIndex = findMemoryType(memory_requirements.memoryTypeBits,
        VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT);
    CHECK_RESULT(vkAllocateMemory,
        (getDevice(), &allocate_info, nullptr, reinterpret_cast<VkDeviceMemory*>(&vk_vertex_buffer_memory)))
    CHECK_RESULT(vkBindBufferMemory, (getDevice(), static_cast<VkBuffer>(vk_vertex_buffer),
                                         static_cast<VkDeviceMemory>(vk_vertex_buffer_memory), 0))
    CHECK_RESULT(vkMapMemory, (getDevice(), static_cast<VkDeviceMemory>(vk_vertex_buffer_memory), 0,
                                  buffer_create_info.size, 0, &vertex_buffer_mapped))

    buffer_create_info.size  = static_cast<uint32_t>(index_count) * sizeof(GVertex);
    buffer_create_info.usage = VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
    CHECK_RESULT(vkCreateBuffer,
        (getDevice(), &buffer_create_info, nullptr, reinterpret_cast<VkBuffer*>(&vk_index_buffer)))
    vkGetBufferMemoryRequirements(getDevice(), static_cast<VkBuffer>(vk_index_buffer),
        &memory_requirements);
    allocate_info.allocationSize  = memory_requirements.size;
    allocate_info.memoryTypeIndex = findMemoryType(memory_requirements.memoryTypeBits,
        VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT);
    CHECK_RESULT(vkAllocateMemory,
        (getDevice(), &allocate_info, nullptr, reinterpret_cast<VkDeviceMemory*>(&vk_index_buffer_memory)))
    CHECK_RESULT(vkBindBufferMemory, (getDevice(), static_cast<VkBuffer>(vk_index_buffer),
                                         static_cast<VkDeviceMemory>(vk_index_buffer_memory), 0))
    CHECK_RESULT(vkMapMemory, (getDevice(), static_cast<VkDeviceMemory>(vk_index_buffer_memory), 0,
                                  buffer_create_info.size, 0, &index_buffer_mapped))
#endif
}
#endif
