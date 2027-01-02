#include "graphics.hpp"

#if RAIL_ENABLE_GRAPHICS
#if RAIL_VULKAN_BACKEND
#include "vulkan_helper.hpp"

#include <vulkan/vulkan.h>
#else
#include <glad.h>
#endif
#endif
#include <cstring>

using namespace rail;

GTexture_t::GTexture_t()
{
#if RAIL_ENABLE_GRAPHICS
#if RAIL_VULKAN_BACKEND
    createImage();
    createSampler();
#else
    glGenTextures(1, &texture);
#endif
#endif
}

GTexture_t::~GTexture_t()
{
#if RAIL_ENABLE_GRAPHICS
#if RAIL_VULKAN_BACKEND
    vkDestroyImage(getDevice(), static_cast<VkImage>(vk_image), nullptr);
    vkDestroyImageView(getDevice(), static_cast<VkImageView>(vk_image_view), nullptr);
    vkFreeMemory(getDevice(), static_cast<VkDeviceMemory>(vk_image_memory), nullptr);
    vkDestroySampler(getDevice(), static_cast<VkSampler>(vk_sampler), nullptr);
#else
    glDeleteTextures(1, &texture);
#endif
#endif
}

IVec2 GTexture_t::getSize() const
{
#if RAIL_ENABLE_GRAPHICS
    return size;
#else
    return IVec2{ 0, 0 };
#endif
}

uint32_t GTexture_t::getLayers() const
{
#if RAIL_ENABLE_GRAPHICS
    return layer_count;
#else
    return 0;
#endif
}

void GTexture_t::upload(const uint8_t* pixels, uint32_t width, uint32_t height, uint32_t layers)
{
#if RAIL_ENABLE_GRAPHICS
    if (layers <= 0) layer_count = 1;
    else
        layer_count = layers;

#if RAIL_VULKAN_BACKEND
    vkDeviceWaitIdle(getDevice());
    vkDestroyImage(getDevice(), static_cast<VkImage>(vk_image), nullptr);
    vkDestroyImageView(getDevice(), static_cast<VkImageView>(vk_image_view), nullptr);
    vkFreeMemory(getDevice(), static_cast<VkDeviceMemory>(vk_image_memory), nullptr);

    size = { static_cast<int>(width), static_cast<int>(height) };
    createImage();

    // create buffer, upload data to buffer
    const size_t image_length = static_cast<size_t>(width * height * layer_count * 4);
    VkBuffer temp_buffer;
    VkDeviceMemory temp_memory;
    VkBufferCreateInfo buffer_create_info{};
    buffer_create_info.sType       = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    buffer_create_info.size        = image_length;
    buffer_create_info.usage       = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    buffer_create_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    CHECK_RESULT(vkCreateBuffer, (getDevice(), &buffer_create_info, nullptr, &temp_buffer))
    VkMemoryRequirements memory_requirements;
    vkGetBufferMemoryRequirements(getDevice(), temp_buffer, &memory_requirements);
    VkMemoryAllocateInfo allocate_info{};
    allocate_info.sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocate_info.allocationSize  = memory_requirements.size;
    allocate_info.memoryTypeIndex = findMemoryType(memory_requirements.memoryTypeBits,
        VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT);
    CHECK_RESULT(vkAllocateMemory, (getDevice(), &allocate_info, nullptr, &temp_memory))
    CHECK_RESULT(vkBindBufferMemory, (getDevice(), temp_buffer, temp_memory, 0))
    void* mapped;
    CHECK_RESULT(vkMapMemory, (getDevice(), temp_memory, 0, image_length, 0, &mapped))
    memcpy(mapped, pixels, image_length);
    vkUnmapMemory(getDevice(), temp_memory);
    VkImageMemoryBarrier memory_barrier{};
    memory_barrier.sType                           = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    memory_barrier.oldLayout                       = VK_IMAGE_LAYOUT_UNDEFINED;
    memory_barrier.newLayout                       = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    memory_barrier.srcQueueFamilyIndex             = VK_QUEUE_FAMILY_IGNORED;
    memory_barrier.dstQueueFamilyIndex             = VK_QUEUE_FAMILY_IGNORED;
    memory_barrier.image                           = static_cast<VkImage>(vk_image);
    memory_barrier.subresourceRange.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT;
    memory_barrier.subresourceRange.baseMipLevel   = 0;
    memory_barrier.subresourceRange.levelCount     = 1;
    memory_barrier.subresourceRange.baseArrayLayer = 0;
    memory_barrier.subresourceRange.layerCount     = layer_count;
    memory_barrier.srcAccessMask                   = 0;
    VkPipelineStageFlags src_stage                 = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
    memory_barrier.dstAccessMask                   = VK_ACCESS_TRANSFER_WRITE_BIT;
    VkPipelineStageFlags dst_stage                 = VK_PIPELINE_STAGE_TRANSFER_BIT;
    VkCommandBufferAllocateInfo cmd_allocate_info{};
    cmd_allocate_info.sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    cmd_allocate_info.level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cmd_allocate_info.commandPool        = static_cast<VkCommandPool>(owner.lock()->getCommandPool());
    cmd_allocate_info.commandBufferCount = 1;
    VkCommandBuffer cmd_buffer;
    CHECK_RESULT(vkAllocateCommandBuffers, (getDevice(), &cmd_allocate_info, &cmd_buffer))
    VkCommandBufferBeginInfo begin_info{};
    begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin_info.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    CHECK_RESULT(vkBeginCommandBuffer, (cmd_buffer, &begin_info))
    vkCmdPipelineBarrier(cmd_buffer, src_stage, dst_stage, 0, 0, nullptr, 0, nullptr, 1, &memory_barrier);
    VkBufferImageCopy image_copy{};
    image_copy.bufferOffset                    = 0;
    image_copy.bufferRowLength                 = 0;
    image_copy.bufferImageHeight               = 0;
    image_copy.imageSubresource.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT;
    image_copy.imageSubresource.mipLevel       = 0;
    image_copy.imageSubresource.baseArrayLayer = 0;
    image_copy.imageSubresource.layerCount     = layer_count;
    image_copy.imageOffset                     = { 0, 0, 0 };
    image_copy.imageExtent = { static_cast<uint32_t>(size.x), static_cast<uint32_t>(size.y), 1 };
    vkCmdCopyBufferToImage(cmd_buffer, temp_buffer, static_cast<VkImage>(vk_image),
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &image_copy);
    memory_barrier.oldLayout     = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    memory_barrier.newLayout     = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    memory_barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    src_stage                    = VK_PIPELINE_STAGE_TRANSFER_BIT;
    memory_barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    dst_stage                    = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
    vkCmdPipelineBarrier(cmd_buffer, src_stage, dst_stage, 0, 0, nullptr, 0, nullptr, 1, &memory_barrier);
    CHECK_RESULT(vkEndCommandBuffer, (cmd_buffer))
    VkSubmitInfo submit_info{};
    submit_info.sType              = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submit_info.commandBufferCount = 1;
    submit_info.pCommandBuffers    = &cmd_buffer;
    CHECK_RESULT(vkQueueSubmit, (getGraphicsQueue(), 1, &submit_info, VK_NULL_HANDLE))
    CHECK_RESULT(vkQueueWaitIdle, (getGraphicsQueue()))
    vkFreeCommandBuffers(getDevice(), static_cast<VkCommandPool>(owner.lock()->getCommandPool()), 1,
        &cmd_buffer);
    vkFreeMemory(getDevice(), temp_memory, nullptr);
    vkDestroyBuffer(getDevice(), temp_buffer, nullptr);
#else
    glBindTexture(GL_TEXTURE_2D_ARRAY, texture);
    glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_SRGB8_ALPHA8, static_cast<GLsizei>(width),
        static_cast<GLsizei>(height), static_cast<GLsizei>(layer_count), 0, GL_RGBA, GL_UNSIGNED_BYTE,
        pixels);
    size = { static_cast<int>(width), static_cast<int>(height) };
#endif
    setFlags(flags);
#endif
}

void GTexture_t::setFlags(GTextureMode config)
{
#if RAIL_ENABLE_GRAPHICS
    flags = config;

#if RAIL_VULKAN_BACKEND
    vkDestroySampler(getDevice(), static_cast<VkSampler>(vk_sampler), nullptr);
    createSampler();
#else
    glBindTexture(GL_TEXTURE_2D_ARRAY, texture);
    if (flags & TEXTURE_INTERPOLATION_LINEAR)
    {
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    }
    else
    {
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    }
    if (flags & TEXTURE_SAMPLER_REPEATING)
    {
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_R, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }
    else
    {
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }
#endif
#endif
}

GTextureMode GTexture_t::getFlags() const
{
#if RAIL_ENABLE_GRAPHICS
    return flags;
#else
    return TEXTURE_DEFAULT_CONFIG;
#endif
}

void GTexture_t::setInterpolation(bool pixel_perfect)
{
#if RAIL_ENABLE_GRAPHICS
    if (pixel_perfect) setFlags(flags & static_cast<GTextureMode>(~TEXTURE_INTERPOLATION_LINEAR));
    else
        setFlags(flags | TEXTURE_INTERPOLATION_LINEAR);
#endif
}

void GTexture_t::setSampler(bool repeating)
{
#if RAIL_ENABLE_GRAPHICS
    if (repeating) setFlags(flags | TEXTURE_SAMPLER_REPEATING);
    else
        setFlags(flags & static_cast<GTextureMode>(~TEXTURE_SAMPLER_REPEATING));
#endif
}

void GTexture_t::setBlending(bool translucent)
{
#if RAIL_ENABLE_GRAPHICS
    if (translucent) setFlags(flags | TEXTURE_BLENDING_TRANSLUCENT);
    else
        setFlags(flags & static_cast<GTextureMode>(~TEXTURE_BLENDING_TRANSLUCENT));
#endif
}

#if !RAIL_VULKAN_BACKEND
void GTexture_t::bind(uint32_t slot)
{
#if RAIL_ENABLE_GRAPHICS
    glActiveTexture(GL_TEXTURE0 + slot);
    glBindTexture(GL_TEXTURE_2D_ARRAY, texture);
#endif
}
#endif

#if RAIL_VULKAN_BACKEND
void GTexture_t::createImage()
{
#if RAIL_ENABLE_GRAPHICS
    VkImageCreateInfo image_create_info{};
    image_create_info.sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    image_create_info.imageType     = VK_IMAGE_TYPE_2D;
    image_create_info.extent        = { static_cast<uint32_t>(size.x), static_cast<uint32_t>(size.y), 1 };
    image_create_info.mipLevels     = 1;
    image_create_info.arrayLayers   = layer_count;
    image_create_info.format        = VK_FORMAT_R8G8B8A8_SRGB;
    image_create_info.tiling        = VK_IMAGE_TILING_OPTIMAL;
    image_create_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    image_create_info.usage         = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    image_create_info.sharingMode   = VK_SHARING_MODE_EXCLUSIVE;
    image_create_info.samples       = VK_SAMPLE_COUNT_1_BIT;
    CHECK_RESULT(vkCreateImage,
        (getDevice(), &image_create_info, nullptr, reinterpret_cast<VkImage*>(&vk_image)))
    VkMemoryRequirements memory_requirements;
    vkGetImageMemoryRequirements(getDevice(), static_cast<VkImage>(vk_image), &memory_requirements);
    VkMemoryAllocateInfo allocate_info{};
    allocate_info.sType          = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocate_info.allocationSize = memory_requirements.size;
    allocate_info.memoryTypeIndex =
        findMemoryType(memory_requirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    CHECK_RESULT(vkAllocateMemory,
        (getDevice(), &allocate_info, nullptr, reinterpret_cast<VkDeviceMemory*>(&vk_image_memory)))
    CHECK_RESULT(vkBindImageMemory,
        (getDevice(), static_cast<VkImage>(vk_image), static_cast<VkDeviceMemory>(vk_image_memory), 0))
    VkImageViewCreateInfo view_create_info{};
    view_create_info.sType                           = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    view_create_info.image                           = static_cast<VkImage>(vk_image);
    view_create_info.viewType                        = VK_IMAGE_VIEW_TYPE_2D_ARRAY;
    view_create_info.format                          = VK_FORMAT_R8G8B8A8_SRGB;
    view_create_info.subresourceRange.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT;
    view_create_info.subresourceRange.baseMipLevel   = 0;
    view_create_info.subresourceRange.levelCount     = 1;
    view_create_info.subresourceRange.baseArrayLayer = 0;
    view_create_info.subresourceRange.layerCount     = layer_count;
    CHECK_RESULT(vkCreateImageView,
        (getDevice(), &view_create_info, nullptr, reinterpret_cast<VkImageView*>(&vk_image_view)))
#endif
}

void GTexture_t::createSampler()
{
#if RAIL_ENABLE_GRAPHICS
    VkSamplerCreateInfo create_info{};
    create_info.sType     = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    create_info.magFilter = (flags & TEXTURE_INTERPOLATION_LINEAR) ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
    create_info.minFilter = create_info.magFilter;
    create_info.addressModeU = (flags & TEXTURE_SAMPLER_REPEATING) ? VK_SAMPLER_ADDRESS_MODE_REPEAT
                                                                   : VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    create_info.addressModeV = create_info.addressModeU;
    create_info.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    create_info.anisotropyEnable        = VK_FALSE;
    create_info.maxAnisotropy           = 0.0f;
    create_info.borderColor             = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
    create_info.unnormalizedCoordinates = VK_FALSE;
    create_info.compareEnable           = VK_FALSE;
    create_info.compareOp               = VK_COMPARE_OP_ALWAYS;
    create_info.mipmapMode              = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    create_info.mipLodBias              = 0.0f;
    create_info.minLod                  = 0.0f;
    create_info.maxLod                  = 0.0f;
    CHECK_RESULT(vkCreateSampler,
        (getDevice(), &create_info, nullptr, reinterpret_cast<VkSampler*>(&vk_sampler)))
#endif
}

APIObject GTexture_t::getView()
{
#if RAIL_ENABLE_GRAPHICS
    return vk_image_view;
#else
    return nullptr;
#endif
}
APIObject GTexture_t::getSampler()
{
#if RAIL_ENABLE_GRAPHICS
    return vk_sampler;
#else
    return nullptr;
#endif
}
#endif
