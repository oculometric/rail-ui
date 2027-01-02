#include "graphics.hpp"

#include "context.hpp"
#include "embedded_data.hpp"
#include "metrics.hpp"

#include <algorithm>
#include <cstring>
#if RAIL_ENABLE_GRAPHICS
#if RAIL_VULKAN_BACKEND
#include "vulkan_helper.hpp"
#else
#include <glad.h>
#endif
#endif

using namespace rail;

#if RAIL_ENABLE_GRAPHICS

#define ENABLE_FRONT_TO_BACK_FOR_OPAQUES 1

#if RAIL_VULKAN_BACKEND
struct ShaderParams
{
    float max_layer;
    uint8_t padding0[4];
    float viewport_size[2];
    uint32_t use_dithering;
    uint32_t debug_mode;
    uint8_t padding1[40];
};
#endif

#endif

Graphics_t::~Graphics_t()
{
#if RAIL_ENABLE_GRAPHICS
#if RAIL_VULKAN_BACKEND
    vkDeviceWaitIdle(getDevice());
    vkUnmapMemory(getDevice(), static_cast<VkDeviceMemory>(vk_uniform_buffer_memory));
    vkFreeMemory(getDevice(), static_cast<VkDeviceMemory>(vk_uniform_buffer_memory), nullptr);
    vkDestroyBuffer(getDevice(), static_cast<VkBuffer>(vk_uniform_buffer), nullptr);
    vkDestroyCommandPool(getDevice(), static_cast<VkCommandPool>(vk_command_pool), nullptr);
    vkDestroyDescriptorPool(getDevice(), static_cast<VkDescriptorPool>(vk_descriptor_pool), nullptr);
    vkDestroyDescriptorSetLayout(getDevice(), static_cast<VkDescriptorSetLayout>(vk_descriptor_set_layout),
        nullptr);
    vkDestroyPipelineLayout(getDevice(), static_cast<VkPipelineLayout>(vk_pipeline_layout), nullptr);
    vkDestroyShaderModule(getDevice(), static_cast<VkShaderModule>(vk_vertex_module), nullptr);
    vkDestroyShaderModule(getDevice(), static_cast<VkShaderModule>(vk_fragment_module), nullptr);
    vkDestroyPipeline(getDevice(), static_cast<VkPipeline>(vk_opaque_pipeline), nullptr);
    vkDestroyPipeline(getDevice(), static_cast<VkPipeline>(vk_translucent_pipeline), nullptr);
    vkDestroyPipeline(getDevice(), static_cast<VkPipeline>(vk_debug_pipeline), nullptr);
    vkDestroyRenderPass(getDevice(), static_cast<VkRenderPass>(vk_render_pass), nullptr);
    destroySwapchain();
#else
    glDeleteProgram(unified_shader);
    glDeleteQueries(1, &query_id);
#endif
#endif
}

void Graphics_t::setClearColour(FVec3 new_colour)
{
#if RAIL_ENABLE_GRAPHICS
    clear_colour = new_colour;
#endif
}

void Graphics_t::setShowComplexityView(bool show_complexity_view)
{
#if RAIL_ENABLE_GRAPHICS
    debug_complexity = show_complexity_view;
#endif
}

void Graphics_t::setEnablePixelPerfect(bool enable_pixel_perfect)
{
#if RAIL_ENABLE_GRAPHICS
    pixel_perfect           = enable_pixel_perfect;
    global_requires_rebuild = true;
#endif
}

GPrimitive Graphics_t::createPrimitive()
{
#if RAIL_ENABLE_GRAPHICS
    GPrimitive prim = std::shared_ptr<GPrimitive_t>(new GPrimitive_t(weak_self));
    allocated_primitives.push_back(prim);
    return prim;
#else
    return nullptr;
#endif
}

GTexture Graphics_t::createTexture()
{
#if RAIL_ENABLE_GRAPHICS
    GTexture t = std::shared_ptr<GTexture_t>(new GTexture_t());
#if RAIL_VULKAN_BACKEND
    t->owner = weak_self;
#endif
    return t;
#else
    return nullptr;
#endif
}

GMesh Graphics_t::createMesh()
{
#if RAIL_ENABLE_GRAPHICS
    GMesh m = std::shared_ptr<GMesh_t>(new GMesh_t());
#if RAIL_VULKAN_BACKEND
    m->owner = weak_self;
#endif
    return m;
#else
    return nullptr;
#endif
}

GTexture Graphics_t::getDefaultSliceAtlas() const
{
#if RAIL_ENABLE_GRAPHICS && RAIL_ENABLE_DEFAULT_RESOURCES
    return default_slice_atlas;
#else
    return nullptr;
#endif
}

GAtlasGrid Graphics_t::getDefaultFontAtlas() const
{
#if RAIL_ENABLE_GRAPHICS && RAIL_ENABLE_DEFAULT_RESOURCES
    // return {
    //     { default_font_atlas,  0 },
    //     {                 10, 18 },
    //     {                  8, 16 },
    //     {                  1,  1 }
    // };
    return {
        { default_font_atlas,  0 },
        {                 14, 18 },
        {                 12, 16 },
        {                  1,  1 }
    };
#else
    return GAtlasGrid();
#endif
}

GTexture Graphics_t::getDefaultIconAtlas() const
{
#if RAIL_ENABLE_GRAPHICS && RAIL_ENABLE_DEFAULT_RESOURCES
    return default_icon_atlas;
#else
    return nullptr;
#endif
}

GTexture Graphics_t::getBlendTexture() const
{
#if RAIL_ENABLE_GRAPHICS && RAIL_ENABLE_DEFAULT_RESOURCES
    return blend_texture;
#else
    return nullptr;
#endif
}

void Graphics_t::render()
{
#if RAIL_ENABLE_GRAPHICS
    IVec2 window_size      = owner.lock()->getSize();
    const bool transparent = owner.lock()->hasTransparentFramebuffer();

#if RAIL_VULKAN_BACKEND
#else
    float world_to_clip[16] = {
        2.0f / window_size.x, 0, 0, 0,  //
        0, -2.0f / window_size.y, 0, 0, //
        0, 0, -2, 0,                    //
        -1, 1, 1, 1                     //
    };
#endif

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
            RAIL_CHECK(prim.expired(), "rail::GPrimitive is invalid at draw time, this should never happen")
            if (prim.lock()->getModificationFlags() & DIRTY_STATE_REORDERED)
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
        allocated_primitives.end(), [](std::weak_ptr<GPrimitive_t> a, std::weak_ptr<GPrimitive_t> b) -> bool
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
    for (std::weak_ptr<GPrimitive_t> p : allocated_primitives)
    {
        GTexture t;
        size_t quads = p.lock()->generateGeometry(t, nullptr, 0, false);
        if (!global_rebuild)
        {
            if ((p.lock()->getModificationFlags() & DIRTY_STATE_COUNT_CHANGED) &&
                current_index <= minimum_order_modified_index)
            {
                minimum_order_modified_index = current_index;
                buffer_needs_upload          = true;
            }
            if ((p.lock()->getModificationFlags() & (DIRTY_STATE_MODIFIED | DIRTY_STATE_COUNT_CHANGED)) &&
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
        GTexture texture;
        uint32_t quad_start = 0;
        uint32_t quad_count = 0;
        bool is_opaque      = true;
    };
    std::vector<DrawInstruction> draws;
    size_t quad_start = 0;
    float z           = 0.0f;
    for (size_t i = 0; i < allocated_primitives.size(); ++i)
    {
        GTexture texture = colour_test_texture;
        GPrimitive prim  = allocated_primitives[i].lock();
        const FVec2 primitive_bounds_min =
            (prim->transform_pointer ? (*prim->transform_pointer) : FVec2{ 0, 0 }) + prim->data.position;
        const FVec2 primitive_bounds_size = prim->data.size;
        const bool intersection_test      = doesIntersect(FVec2{ 0, 0 },
            FVec2{ static_cast<float>(window_size.x), static_cast<float>(window_size.y) },
            primitive_bounds_min, primitive_bounds_size);

        size_t quad_count;
        if (global_rebuild ||
            ((prim->getModificationFlags() & DIRTY_STATE_MODIFIED) && intersection_test) ||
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
        else if (prim->getModificationFlags() & DIRTY_STATE_MODIFIED)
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
        bool draw_transparent = static_cast<bool>(texture->getFlags() & TEXTURE_BLENDING_TRANSLUCENT);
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
    if (!draws.empty())
    {
        for (auto it = draws.begin(); it != draws.end() - 1;)
        {
            if ((it->texture == (it + 1)->texture) &&
                (it->quad_start + it->quad_count == (it + 1)->quad_start))
            {
                it->quad_count += (it + 1)->quad_count;
                it = draws.erase(it + 1);
                if (it == draws.end()) break;
            }
            else
                ++it;
        }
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

#if RAIL_VULKAN_BACKEND
    if (current_swapchain_size != window_size)
    {
        if (window_size == IVec2{ 0, 0 }) return;

        // resize swapchain
        destroySwapchain();
        createSwapchainAndDependentResources();
        window_size = current_swapchain_size;
    }

    // acquire frame
    ++frame_index;
    uint32_t image_index = 0;

    {
        VkResult _result = vkWaitForFences(getDevice(), 1,
            reinterpret_cast<VkFence*>(&vk_in_flight_fences[frame_index % vk_in_flight_fences.size()]),
            VK_TRUE, 10000000);
        if (_result == VK_TIMEOUT) return;
        else if (_result != VK_SUCCESS)
        {
            RAIL_CHECK(true, "vkWaitForFences failed with error " + vk::to_string((vk::Result)_result))
            return;
        }
    }
    CHECK_RESULT(vkResetFences,
        (getDevice(), 1,
            reinterpret_cast<VkFence*>(&vk_in_flight_fences[frame_index % vk_in_flight_fences.size()])))

    VkResult acquire_result =
        vkAcquireNextImageKHR(getDevice(), static_cast<VkSwapchainKHR>(vk_swapchain), UINT64_MAX,
            static_cast<VkSemaphore>(vk_available_semaphores[frame_index % vk_in_flight_fences.size()]),
            VK_NULL_HANDLE, &image_index);
    // abomination
    while (acquire_result == VK_ERROR_OUT_OF_DATE_KHR)
    {
        destroySwapchain();
        createSwapchainAndDependentResources();
        ++frame_index;
        CHECK_RESULT(vkResetFences,
            (getDevice(), 1,
                reinterpret_cast<VkFence*>(&vk_in_flight_fences[frame_index % vk_in_flight_fences.size()])))
        acquire_result =
            vkAcquireNextImageKHR(getDevice(), static_cast<VkSwapchainKHR>(vk_swapchain), UINT64_MAX,
                static_cast<VkSemaphore>(vk_available_semaphores[frame_index % vk_in_flight_fences.size()]),
                VK_NULL_HANDLE, &image_index);
        window_size = current_swapchain_size;
    }

    // begin command buffer
    CHECK_RESULT(vkResetCommandBuffer,
        (static_cast<VkCommandBuffer>(vk_command_buffers[frame_index % vk_in_flight_fences.size()]), 0))

    VkCommandBufferBeginInfo cmd_buffer_begin_info{};
    cmd_buffer_begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    CHECK_RESULT(vkBeginCommandBuffer,
        (static_cast<VkCommandBuffer>(vk_command_buffers[frame_index % vk_in_flight_fences.size()]),
            &cmd_buffer_begin_info))
    // vkCmdResetQueryPool(static_cast<VkCommandBuffer>(buffer), static_cast<VkQueryPool>(query_pool), 0,
    // 512);
    VkRenderPassBeginInfo render_pass_begin_info{};
    render_pass_begin_info.sType             = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    render_pass_begin_info.renderPass        = static_cast<VkRenderPass>(vk_render_pass);
    render_pass_begin_info.framebuffer       = static_cast<VkFramebuffer>(vk_framebuffers[image_index]);
    render_pass_begin_info.renderArea.offset = { 0, 0 };
    render_pass_begin_info.renderArea.extent = { static_cast<uint32_t>(window_size.x),
        static_cast<uint32_t>(window_size.y) };
    std::vector<VkClearValue> actual_clears;
    VkClearColorValue main_colour_clear;
    if (debug_complexity)
    {
        main_colour_clear.float32[0] = 0.0f;
        main_colour_clear.float32[1] = 0.0f;
        main_colour_clear.float32[2] = 0.0f;
        main_colour_clear.float32[3] = 0.0f;
    }
    else
    {
        main_colour_clear.float32[0] = transparent ? 0.0f : pow(clear_colour.r, 2.2f);
        main_colour_clear.float32[1] = transparent ? 0.0f : pow(clear_colour.g, 2.2f);
        main_colour_clear.float32[2] = transparent ? 0.0f : pow(clear_colour.b, 2.2f);
        main_colour_clear.float32[3] = transparent ? 0.0f : 1.0f;
    }
    VkClearValue temp;
    temp.color = main_colour_clear;
    actual_clears.push_back(temp);
    VkClearDepthStencilValue depth_clear;
    depth_clear.depth   = 1.0f;
    depth_clear.stencil = 0;
    temp                = VkClearValue{};
    temp.depthStencil   = depth_clear;
    actual_clears.push_back(temp);
    render_pass_begin_info.clearValueCount = static_cast<uint32_t>(actual_clears.size());
    render_pass_begin_info.pClearValues    = actual_clears.data();
    vkCmdBeginRenderPass(
        static_cast<VkCommandBuffer>(vk_command_buffers[frame_index % vk_in_flight_fences.size()]),
        &render_pass_begin_info, VK_SUBPASS_CONTENTS_INLINE);
    VkRect2D scissor{};
    scissor.offset = { 0, 0 };
    scissor.extent = { render_pass_begin_info.renderArea.extent.width,
        render_pass_begin_info.renderArea.extent.height };
    VkViewport viewport{};
    viewport.x        = 0.0f;
    viewport.y        = 0.0f;
    viewport.width    = static_cast<float>(scissor.extent.width);
    viewport.height   = static_cast<float>(scissor.extent.height);
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;
    vkCmdSetViewport(
        static_cast<VkCommandBuffer>(vk_command_buffers[frame_index % vk_in_flight_fences.size()]), 0, 1,
        &viewport);
    vkCmdSetScissor(
        static_cast<VkCommandBuffer>(vk_command_buffers[frame_index % vk_in_flight_fences.size()]), 0, 1,
        &scissor);

    // update uniform buffer
    ShaderParams* param_buffer = reinterpret_cast<ShaderParams*>(vk_uniform_buffer_mapped);
    param_buffer[0].max_layer  = z;
    param_buffer[1].max_layer  = z;
    FVec2 viewport_size        = window_size;
    memcpy(param_buffer[0].viewport_size, reinterpret_cast<float*>(&viewport_size), sizeof(float) * 2);
    memcpy(param_buffer[1].viewport_size, reinterpret_cast<float*>(&viewport_size), sizeof(float) * 2);
    param_buffer[0].use_dithering = true;
    param_buffer[1].use_dithering = false;
    param_buffer[0].debug_mode    = debug_complexity;
    param_buffer[1].debug_mode    = debug_complexity;
    // create or destroy descriptor sets as needed
    size_t descriptor_sets_required = draws.size();
    if (descriptor_sets_required > vk_descriptor_sets.size())
    {
        size_t needing_init = descriptor_sets_required - vk_descriptor_sets.size();
        vk_descriptor_sets.resize(descriptor_sets_required);
        const std::vector<VkDescriptorSetLayout> set_layouts(needing_init,
            static_cast<VkDescriptorSetLayout>(vk_descriptor_set_layout));
        VkDescriptorSetAllocateInfo descriptor_set_alloc_info{};
        descriptor_set_alloc_info.sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
        descriptor_set_alloc_info.descriptorPool     = static_cast<VkDescriptorPool>(vk_descriptor_pool);
        descriptor_set_alloc_info.descriptorSetCount = static_cast<uint32_t>(needing_init);
        descriptor_set_alloc_info.pSetLayouts        = set_layouts.data();
        CHECK_RESULT(vkAllocateDescriptorSets,
            (getDevice(), &descriptor_set_alloc_info,
                reinterpret_cast<VkDescriptorSet*>(vk_descriptor_sets.data()) +
                    (vk_descriptor_sets.size() - needing_init)))
        buffer_needs_upload = true;
    }
    else if (descriptor_sets_required < vk_descriptor_sets.size())
    {
        size_t needing_free = vk_descriptor_sets.size() - descriptor_sets_required;
        vkFreeDescriptorSets(getDevice(), static_cast<VkDescriptorPool>(vk_descriptor_pool),
            static_cast<uint32_t>(needing_free),
            reinterpret_cast<const VkDescriptorSet*>(vk_descriptor_sets.data()) +
                (vk_descriptor_sets.size() - needing_free));
        vk_descriptor_sets.resize(descriptor_sets_required);
        buffer_needs_upload = true;
    }
    // go through each draw call, and apply bindings (buffer and texture)
    if (buffer_needs_upload)
    {
        for (size_t i = 0; i < draws.size(); ++i)
        {
            std::array<VkWriteDescriptorSet, 2> descriptor_write;
            VkDescriptorBufferInfo buffer_info{};
            descriptor_write[0].sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
            descriptor_write[0].pNext           = nullptr;
            descriptor_write[0].dstSet          = static_cast<VkDescriptorSet>(vk_descriptor_sets[i]);
            descriptor_write[0].dstBinding      = 0;
            descriptor_write[0].dstArrayElement = 0;
            descriptor_write[0].descriptorCount = 1;
            buffer_info.buffer                  = static_cast<VkBuffer>(vk_uniform_buffer);
            buffer_info.offset                  = draws[i].is_opaque ? 0 : sizeof(ShaderParams);
            buffer_info.range                   = sizeof(ShaderParams);
            descriptor_write[0].descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
            descriptor_write[0].pBufferInfo     = &buffer_info;
            VkDescriptorImageInfo image_info{};
            descriptor_write[1].sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
            descriptor_write[1].pNext           = nullptr;
            descriptor_write[1].dstSet          = static_cast<VkDescriptorSet>(vk_descriptor_sets[i]);
            descriptor_write[1].dstBinding      = 1;
            descriptor_write[1].dstArrayElement = 0;
            descriptor_write[1].descriptorCount = 1;
            image_info.imageLayout              = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            image_info.imageView                = static_cast<VkImageView>(draws[i].texture->getView());
            image_info.sampler                  = static_cast<VkSampler>(draws[i].texture->getSampler());
            descriptor_write[1].descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
            descriptor_write[1].pImageInfo      = &image_info;
            vkUpdateDescriptorSets(getDevice(), static_cast<uint32_t>(descriptor_write.size()),
                descriptor_write.data(), 0, nullptr);
        }
    }

    const VkBuffer vertex_buffers[]  = { static_cast<VkBuffer>(mesh->vk_vertex_buffer) };
    constexpr VkDeviceSize offsets[] = { 0 };
    vkCmdBindVertexBuffers(
        static_cast<VkCommandBuffer>(vk_command_buffers[frame_index % vk_in_flight_fences.size()]), 0, 1,
        vertex_buffers, offsets);
    vkCmdBindIndexBuffer(
        static_cast<VkCommandBuffer>(vk_command_buffers[frame_index % vk_in_flight_fences.size()]),
        static_cast<VkBuffer>(mesh->vk_index_buffer), 0, VK_INDEX_TYPE_UINT16);

    // submit draw calls
    for (const auto& batch : super_batches)
    {
#if ENABLE_FRONT_TO_BACK_FOR_OPAQUES
        if (batch.opaque)
        {
            // do front-to-back stencil tested rendering
            vkCmdBindPipeline(
                static_cast<VkCommandBuffer>(vk_command_buffers[frame_index % vk_in_flight_fences.size()]),
                VK_PIPELINE_BIND_POINT_GRAPHICS,
                static_cast<VkPipeline>(debug_complexity ? vk_debug_pipeline : vk_opaque_pipeline));
            for (size_t i = batch.end_index; i > batch.start_index; --i)
            {
                const auto& draw            = draws[i - 1];
                VkDescriptorSet binding_set = static_cast<VkDescriptorSet>(vk_descriptor_sets[i - 1]);
                vkCmdBindDescriptorSets(static_cast<VkCommandBuffer>(
                                            vk_command_buffers[frame_index % vk_in_flight_fences.size()]),
                    VK_PIPELINE_BIND_POINT_GRAPHICS, static_cast<VkPipelineLayout>(vk_pipeline_layout), 0,
                    1, &binding_set, 0, nullptr);
                vkCmdDrawIndexed(static_cast<VkCommandBuffer>(
                                     vk_command_buffers[frame_index % vk_in_flight_fences.size()]),
                    draw.quad_count * 6, 1, draw.quad_start * 6, 0, 0);
            }
        }
        else
#endif
        {
            // do back-to-front blended rendering
            vkCmdBindPipeline(
                static_cast<VkCommandBuffer>(vk_command_buffers[frame_index % vk_in_flight_fences.size()]),
                VK_PIPELINE_BIND_POINT_GRAPHICS,
                static_cast<VkPipeline>(debug_complexity ? vk_debug_pipeline : vk_translucent_pipeline));
            for (size_t i = batch.start_index; i < batch.end_index; ++i)
            {
                const auto& draw            = draws[i];
                VkDescriptorSet binding_set = static_cast<VkDescriptorSet>(vk_descriptor_sets[i]);
                vkCmdBindDescriptorSets(static_cast<VkCommandBuffer>(
                                            vk_command_buffers[frame_index % vk_in_flight_fences.size()]),
                    VK_PIPELINE_BIND_POINT_GRAPHICS, static_cast<VkPipelineLayout>(vk_pipeline_layout), 0,
                    1, &binding_set, 0, nullptr);
                vkCmdDrawIndexed(static_cast<VkCommandBuffer>(
                                     vk_command_buffers[frame_index % vk_in_flight_fences.size()]),
                    draw.quad_count * 6, 1, draw.quad_start * 6, 0, 0);
            }
        }
    }

    // TODO: query GPU time

    vkCmdEndRenderPass(
        static_cast<VkCommandBuffer>(vk_command_buffers[frame_index % vk_in_flight_fences.size()]));
    CHECK_RESULT(vkEndCommandBuffer,
        (static_cast<VkCommandBuffer>(vk_command_buffers[frame_index % vk_in_flight_fences.size()])))
    VkSubmitInfo submit_info{};
    submit_info.sType                            = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    const VkSemaphore wait_semaphores[]          = { static_cast<VkSemaphore>(
        vk_available_semaphores[frame_index % vk_available_semaphores.size()]) };
    constexpr VkPipelineStageFlags wait_stages[] = { VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT };
    submit_info.waitSemaphoreCount               = 1;
    submit_info.pWaitSemaphores                  = wait_semaphores;
    submit_info.pWaitDstStageMask                = wait_stages;
    submit_info.commandBufferCount               = 1;
    VkCommandBuffer cmd_buf =
        static_cast<VkCommandBuffer>(vk_command_buffers[frame_index % vk_in_flight_fences.size()]);
    submit_info.pCommandBuffers           = &cmd_buf;
    const VkSemaphore signal_semaphores[] = { static_cast<VkSemaphore>(
        vk_completed_semaphores[image_index]) };
    submit_info.signalSemaphoreCount      = 1;
    submit_info.pSignalSemaphores         = signal_semaphores;
    CHECK_RESULT(vkQueueSubmit,
        (getGraphicsQueue(), 1, &submit_info,
            static_cast<VkFence>(vk_in_flight_fences[frame_index % vk_in_flight_fences.size()])))

    VkPresentInfoKHR present_info{};
    present_info.sType              = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    present_info.waitSemaphoreCount = 1;
    present_info.pWaitSemaphores    = signal_semaphores;
    present_info.swapchainCount     = 1;
    present_info.pSwapchains        = reinterpret_cast<VkSwapchainKHR*>(&vk_swapchain);
    present_info.pImageIndices      = &image_index;
    vkQueuePresentKHR(getPresentQueue(), &present_info);
#else
    // viewport and clear
    // glBeginQuery(GL_TIME_ELAPSED, query_id);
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

    // glEndQuery(GL_TIME_ELAPSED);
    // GLint query_result;
    // glQueryCounter(query_id, GL_TIME_ELAPSED);
    // glGetQueryObjectiv(query_id, GL_QUERY_RESULT, &query_result);
    // owner.lock()->getMetrics()->submitDrawTime(static_cast<float>(query_result) / 1000000.0f);
#endif

    owner.lock()->getMetrics()->counter(METRIC_COUNT_DRAWCALLS_SUBMITTED, draws.size());

    primitive_index_marker = 0;
#endif
}

#if RAIL_VULKAN_BACKEND
APIObject Graphics_t::getCommandPool()
{
#if RAIL_ENABLE_GRAPHICS
    return vk_command_pool;
#else
    return nullptr;
#endif
}
#endif

Graphics Graphics_t::create(std::weak_ptr<Context_t> context)
{
    Graphics g = std::shared_ptr<Graphics_t>(new Graphics_t(context));
#if RAIL_ENABLE_GRAPHICS
    g->weak_self = g;

    g->colour_test_texture                         = g->createTexture();
    static constexpr uint8_t test_texture_data[16] = { 0, 0, 0, 255, 255, 0, 0, 255, 0, 255, 0, 255, 255,
        255, 0, 255 };
    g->colour_test_texture->upload(test_texture_data, 2, 2);

#if RAIL_ENABLE_DEFAULT_RESOURCES
    {
        g->default_slice_atlas = g->createTexture();
        uint8_t* temp_buffer   = new uint8_t[atlas95_slices_unpacked_size];
        greyscaleAlphaRLEDecompress(atlas95_slices_bitstream, atlas95_slices_grey_length,
            atlas95_slices_alpha_length, temp_buffer);
        g->default_slice_atlas->upload(temp_buffer, 48, 48, 4);
        g->default_slice_atlas->setBlending(false);
        delete[] temp_buffer;

        g->default_font_atlas = g->createTexture();
        // temp_buffer           = new uint8_t[atlas95_font_unpacked_size];
        // alphaBitstreamDecompress(atlas95_font_bitstream, atlas95_font_bitstream_length, temp_buffer);
        // g->default_font_atlas->upload(temp_buffer, 320, 144, 1);
        temp_buffer = new uint8_t[pserif2_font_unpacked_size];
        alphaBitstreamDecompress(pserif2_font_bitstream, pserif2_font_bitstream_length, temp_buffer);
        g->default_font_atlas->upload(temp_buffer, 448, 144, 1);
        g->default_font_atlas->setBlending(false);
        delete[] temp_buffer;

        g->blend_texture = g->createTexture();
        g->blend_texture->upload(reinterpret_cast<const uint8_t*>(blend_data), 64, 4, 1);
        g->blend_texture->setBlending(true);
    }
#endif

#endif
    return g;
}

Graphics_t::Graphics_t(std::weak_ptr<Context_t> context)
{
#if RAIL_ENABLE_GRAPHICS
    owner = context;

#if RAIL_VULKAN_BACKEND
    // create command pool and buffer
    VkCommandPoolCreateInfo pool_create_info{};
    pool_create_info.sType            = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    pool_create_info.flags            = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    pool_create_info.queueFamilyIndex = getGraphicsQueueFamily();
    CHECK_RESULT(vkCreateCommandPool,
        (getDevice(), &pool_create_info, nullptr, reinterpret_cast<VkCommandPool*>(&vk_command_pool)))

    // create descriptor pool and set layout, and pipeline layout
    std::array<VkDescriptorPoolSize, 2> descriptor_pool_sizes;
    descriptor_pool_sizes[0].type            = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    descriptor_pool_sizes[0].descriptorCount = static_cast<uint32_t>(4096);
    descriptor_pool_sizes[1].type            = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    descriptor_pool_sizes[1].descriptorCount = static_cast<uint32_t>(4096);
    VkDescriptorPoolCreateInfo descriptor_pool_create_info{};
    descriptor_pool_create_info.sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    descriptor_pool_create_info.poolSizeCount = static_cast<uint32_t>(descriptor_pool_sizes.size());
    descriptor_pool_create_info.pPoolSizes    = descriptor_pool_sizes.data();
    descriptor_pool_create_info.flags         = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
    descriptor_pool_create_info.maxSets       = static_cast<uint32_t>(4096);
    CHECK_RESULT(vkCreateDescriptorPool, (getDevice(), &descriptor_pool_create_info, nullptr,
                                             reinterpret_cast<VkDescriptorPool*>(&vk_descriptor_pool)))
    std::array<VkDescriptorSetLayoutBinding, 2> layout_bindings;
    layout_bindings[0].binding            = 0;
    layout_bindings[0].descriptorType     = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    layout_bindings[0].descriptorCount    = 1;
    layout_bindings[0].pImmutableSamplers = nullptr;
    layout_bindings[0].stageFlags         = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    layout_bindings[1].binding            = 1;
    layout_bindings[1].descriptorType     = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    layout_bindings[1].descriptorCount    = 1;
    layout_bindings[1].pImmutableSamplers = nullptr;
    layout_bindings[1].stageFlags         = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    VkDescriptorSetLayoutCreateInfo set_layout_create_info{};
    set_layout_create_info.sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    set_layout_create_info.bindingCount = static_cast<uint32_t>(layout_bindings.size());
    set_layout_create_info.pBindings    = layout_bindings.data();
    CHECK_RESULT(vkCreateDescriptorSetLayout,
        (getDevice(), &set_layout_create_info, nullptr,
            reinterpret_cast<VkDescriptorSetLayout*>(&vk_descriptor_set_layout)))
    VkPipelineLayoutCreateInfo layout_create_info{};
    layout_create_info.sType          = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    layout_create_info.setLayoutCount = 1;
    layout_create_info.pSetLayouts    = reinterpret_cast<VkDescriptorSetLayout*>(&vk_descriptor_set_layout);
    CHECK_RESULT(vkCreatePipelineLayout, (getDevice(), &layout_create_info, nullptr,
                                             reinterpret_cast<VkPipelineLayout*>(&vk_pipeline_layout)))

    // create render pass
    std::array<VkAttachmentDescription, 2> attachments;
    attachments[0].format         = VK_FORMAT_B8G8R8A8_SRGB;
    attachments[0].samples        = VK_SAMPLE_COUNT_1_BIT;
    attachments[0].loadOp         = VK_ATTACHMENT_LOAD_OP_CLEAR;
    attachments[0].storeOp        = VK_ATTACHMENT_STORE_OP_STORE;
    attachments[0].stencilLoadOp  = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    attachments[0].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    attachments[0].initialLayout  = VK_IMAGE_LAYOUT_UNDEFINED;
    attachments[0].finalLayout    = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    attachments[0].flags          = 0;
    attachments[1].format         = VK_FORMAT_D16_UNORM;
    attachments[1].samples        = VK_SAMPLE_COUNT_1_BIT;
    attachments[1].loadOp         = VK_ATTACHMENT_LOAD_OP_CLEAR;
    attachments[1].storeOp        = VK_ATTACHMENT_STORE_OP_STORE;
    attachments[1].stencilLoadOp  = VK_ATTACHMENT_LOAD_OP_CLEAR;
    attachments[1].stencilStoreOp = VK_ATTACHMENT_STORE_OP_STORE;
    attachments[1].initialLayout  = VK_IMAGE_LAYOUT_UNDEFINED;
    attachments[1].finalLayout    = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    attachments[1].flags          = 0;
    std::array<VkAttachmentReference, 2> attachment_refs;
    attachment_refs[0].attachment = 0;
    attachment_refs[0].layout     = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    attachment_refs[1].attachment = 1;
    attachment_refs[1].layout     = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint       = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount    = static_cast<uint32_t>(attachment_refs.size() - 1);
    subpass.pColorAttachments       = attachment_refs.data();
    subpass.pDepthStencilAttachment = &attachment_refs[1];
    VkSubpassDependency dependency{};
    dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
    dependency.dstSubpass = 0;
    dependency.srcStageMask =
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
    dependency.srcAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    dependency.dstStageMask =
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    dependency.dstAccessMask =
        VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    VkRenderPassCreateInfo render_pass_create_info{};
    render_pass_create_info.sType           = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    render_pass_create_info.attachmentCount = static_cast<uint32_t>(attachments.size());
    render_pass_create_info.pAttachments    = attachments.data();
    render_pass_create_info.subpassCount    = 1;
    render_pass_create_info.pSubpasses      = &subpass;
    render_pass_create_info.dependencyCount = 1;
    render_pass_create_info.pDependencies   = &dependency;
    CHECK_RESULT(vkCreateRenderPass,
        (getDevice(), &render_pass_create_info, nullptr, reinterpret_cast<VkRenderPass*>(&vk_render_pass)))

    // load shader
    VkShaderModuleCreateInfo shader_create_info{};
    shader_create_info.sType    = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    shader_create_info.codeSize = vertex_shader_blob_length * 4;
    shader_create_info.pCode    = vertex_shader_blob;
    CHECK_RESULT(vkCreateShaderModule,
        (getDevice(), &shader_create_info, nullptr, reinterpret_cast<VkShaderModule*>(&vk_vertex_module)))
    shader_create_info.codeSize = fragment_shader_blob_length * 4;
    shader_create_info.pCode    = fragment_shader_blob;
    CHECK_RESULT(vkCreateShaderModule,
        (getDevice(), &shader_create_info, nullptr, reinterpret_cast<VkShaderModule*>(&vk_fragment_module)))

    // create pipeline
    std::array<VkDynamicState, 2> dynamic_states = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
    VkPipelineDynamicStateCreateInfo dynamic_state_create_info{};
    dynamic_state_create_info.sType             = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamic_state_create_info.dynamicStateCount = static_cast<uint32_t>(dynamic_states.size());
    dynamic_state_create_info.pDynamicStates    = dynamic_states.data();
    VkPipelineVertexInputStateCreateInfo vertex_input_create_info{};
    vertex_input_create_info.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    VkVertexInputBindingDescription binding_description{};
    binding_description.binding                            = 0;
    binding_description.inputRate                          = VK_VERTEX_INPUT_RATE_VERTEX;
    binding_description.stride                             = sizeof(GVertex);
    vertex_input_create_info.vertexBindingDescriptionCount = 1;
    vertex_input_create_info.pVertexBindingDescriptions    = &binding_description;
    std::array<VkVertexInputAttributeDescription, 4> attribute_descriptions;
    attribute_descriptions[0].binding  = 0;
    attribute_descriptions[0].location = 0;
    attribute_descriptions[0].format   = VK_FORMAT_R32G32B32A32_SFLOAT;
    attribute_descriptions[0].offset   = offsetof(GVertex, position_and_flags);
    attribute_descriptions[1].binding  = 0;
    attribute_descriptions[1].location = 1;
    attribute_descriptions[1].format   = VK_FORMAT_R32G32B32A32_SFLOAT;
    attribute_descriptions[1].offset   = offsetof(GVertex, colour_foreground);
    attribute_descriptions[2].binding  = 0;
    attribute_descriptions[2].location = 2;
    attribute_descriptions[2].format   = VK_FORMAT_R32G32B32A32_SFLOAT;
    attribute_descriptions[2].offset   = offsetof(GVertex, colour_background);
    attribute_descriptions[3].binding  = 0;
    attribute_descriptions[3].location = 3;
    attribute_descriptions[3].format   = VK_FORMAT_R32G32B32A32_SFLOAT;
    attribute_descriptions[3].offset   = offsetof(GVertex, uv_and_size);
    vertex_input_create_info.vertexAttributeDescriptionCount =
        static_cast<uint32_t>(attribute_descriptions.size());
    vertex_input_create_info.pVertexAttributeDescriptions = attribute_descriptions.data();
    VkPipelineInputAssemblyStateCreateInfo input_assembly_create_info{};
    input_assembly_create_info.sType    = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    input_assembly_create_info.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    input_assembly_create_info.primitiveRestartEnable = VK_FALSE;
    VkPipelineViewportStateCreateInfo viewport_state{};
    viewport_state.sType         = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewport_state.viewportCount = 1;
    viewport_state.scissorCount  = 1;
    VkPipelineRasterizationStateCreateInfo rasterizer{};
    rasterizer.sType                   = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterizer.depthClampEnable        = VK_FALSE;
    rasterizer.rasterizerDiscardEnable = VK_FALSE;
    rasterizer.polygonMode             = VK_POLYGON_MODE_FILL;
    rasterizer.lineWidth               = 1.0f;
    rasterizer.cullMode                = VK_CULL_MODE_NONE;
    rasterizer.frontFace               = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rasterizer.depthBiasEnable         = VK_FALSE;
    VkPipelineMultisampleStateCreateInfo multisampling{};
    multisampling.sType                = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampling.sampleShadingEnable  = VK_FALSE;
    multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineDepthStencilStateCreateInfo depth{};
    depth.sType                 = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depth.depthCompareOp        = VK_COMPARE_OP_LESS;
    depth.depthWriteEnable      = VK_TRUE;
    depth.depthTestEnable       = VK_TRUE;
    depth.depthBoundsTestEnable = VK_FALSE;
    depth.stencilTestEnable     = VK_FALSE;
    VkPipelineColorBlendAttachmentState colour_blend_attachment{};
    colour_blend_attachment.colorWriteMask      = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                                                  VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    colour_blend_attachment.blendEnable         = VK_FALSE;
    colour_blend_attachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
    colour_blend_attachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    colour_blend_attachment.colorBlendOp        = VK_BLEND_OP_ADD;
    colour_blend_attachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    colour_blend_attachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    colour_blend_attachment.alphaBlendOp        = VK_BLEND_OP_MAX;
    VkPipelineColorBlendStateCreateInfo color_blending{};
    color_blending.sType           = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    color_blending.logicOpEnable   = VK_FALSE;
    color_blending.attachmentCount = 1;
    color_blending.pAttachments    = &colour_blend_attachment;
    std::array<VkPipelineShaderStageCreateInfo, 2> stage_create_infos;
    stage_create_infos[0].sType               = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stage_create_infos[0].module              = static_cast<VkShaderModule>(vk_vertex_module);
    stage_create_infos[0].pName               = "main";
    stage_create_infos[0].stage               = VK_SHADER_STAGE_VERTEX_BIT;
    stage_create_infos[0].pSpecializationInfo = nullptr;
    stage_create_infos[0].pNext               = nullptr;
    stage_create_infos[0].flags               = 0;
    stage_create_infos[1].sType               = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stage_create_infos[1].module              = static_cast<VkShaderModule>(vk_fragment_module);
    stage_create_infos[1].pName               = "main";
    stage_create_infos[1].stage               = VK_SHADER_STAGE_FRAGMENT_BIT;
    stage_create_infos[1].pSpecializationInfo = nullptr;
    stage_create_infos[1].pNext               = nullptr;
    stage_create_infos[1].flags               = 0;
    VkGraphicsPipelineCreateInfo pipeline_create_info{};
    pipeline_create_info.sType               = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipeline_create_info.stageCount          = static_cast<uint32_t>(stage_create_infos.size());
    pipeline_create_info.pStages             = stage_create_infos.data();
    pipeline_create_info.pVertexInputState   = &vertex_input_create_info;
    pipeline_create_info.pInputAssemblyState = &input_assembly_create_info;
    pipeline_create_info.pViewportState      = &viewport_state;
    pipeline_create_info.pRasterizationState = &rasterizer;
    pipeline_create_info.pMultisampleState   = &multisampling;
    pipeline_create_info.pDepthStencilState  = &depth;
    pipeline_create_info.pColorBlendState    = &color_blending;
    pipeline_create_info.pDynamicState       = &dynamic_state_create_info;
    pipeline_create_info.layout              = static_cast<VkPipelineLayout>(vk_pipeline_layout);
    pipeline_create_info.renderPass          = static_cast<VkRenderPass>(vk_render_pass);
    pipeline_create_info.subpass             = 0;
    CHECK_RESULT(vkCreateGraphicsPipelines, (getDevice(), VK_NULL_HANDLE, 1, &pipeline_create_info, nullptr,
                                                reinterpret_cast<VkPipeline*>(&vk_opaque_pipeline)))
    depth.depthTestEnable               = VK_FALSE;
    colour_blend_attachment.blendEnable = VK_TRUE;
    CHECK_RESULT(vkCreateGraphicsPipelines, (getDevice(), VK_NULL_HANDLE, 1, &pipeline_create_info, nullptr,
                                                reinterpret_cast<VkPipeline*>(&vk_translucent_pipeline)))
    depth.depthTestEnable                       = VK_FALSE;
    colour_blend_attachment.blendEnable         = VK_TRUE;
    colour_blend_attachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    colour_blend_attachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE;
    colour_blend_attachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    colour_blend_attachment.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;
    CHECK_RESULT(vkCreateGraphicsPipelines, (getDevice(), VK_NULL_HANDLE, 1, &pipeline_create_info, nullptr,
                                                reinterpret_cast<VkPipeline*>(&vk_debug_pipeline)))

    createSwapchainAndDependentResources();

    VkCommandBufferAllocateInfo buffer_allocate_info{};
    buffer_allocate_info.sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    buffer_allocate_info.commandPool        = static_cast<VkCommandPool>(vk_command_pool);
    buffer_allocate_info.level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    buffer_allocate_info.commandBufferCount = static_cast<uint32_t>(vk_available_semaphores.size());
    vk_command_buffers.resize(vk_available_semaphores.size());
    CHECK_RESULT(vkAllocateCommandBuffers,
        (getDevice(), &buffer_allocate_info, reinterpret_cast<VkCommandBuffer*>(vk_command_buffers.data())))

    // uniform buffer creation
    VkBufferCreateInfo buffer_create_info{};
    buffer_create_info.sType       = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    buffer_create_info.size        = sizeof(ShaderParams) * 2;
    buffer_create_info.usage       = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
    buffer_create_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    CHECK_RESULT(vkCreateBuffer,
        (getDevice(), &buffer_create_info, nullptr, reinterpret_cast<VkBuffer*>(&vk_uniform_buffer)))
    VkMemoryRequirements memory_requirements;
    vkGetBufferMemoryRequirements(getDevice(), static_cast<VkBuffer>(vk_uniform_buffer),
        &memory_requirements);
    VkMemoryAllocateInfo allocate_info{};
    allocate_info.sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocate_info.allocationSize  = memory_requirements.size;
    allocate_info.memoryTypeIndex = findMemoryType(memory_requirements.memoryTypeBits,
        VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT);
    CHECK_RESULT(vkAllocateMemory, (getDevice(), &allocate_info, nullptr,
                                       reinterpret_cast<VkDeviceMemory*>(&vk_uniform_buffer_memory)))
    CHECK_RESULT(vkBindBufferMemory, (getDevice(), static_cast<VkBuffer>(vk_uniform_buffer),
                                         static_cast<VkDeviceMemory>(vk_uniform_buffer_memory), 0))
    CHECK_RESULT(vkMapMemory, (getDevice(), static_cast<VkDeviceMemory>(vk_uniform_buffer_memory), 0,
                                  buffer_create_info.size, 0, &vk_uniform_buffer_mapped))

    // TODO: query pool and query
    // TODO: multisample support
#else
    {
        unsigned int v_shader  = glCreateShader(GL_VERTEX_SHADER);
        const char* sources[1] = { vertex_shader };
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
            printf("%s\n", error.data());
            RAIL_NEVER(true, "vertex shader compilation failed!")
        }

        unsigned int f_shader = glCreateShader(GL_FRAGMENT_SHADER);
        sources[0]            = fragment_shader;
        glShaderSource(f_shader, 1, sources, nullptr);
        glCompileShader(f_shader);
        glGetShaderiv(f_shader, GL_COMPILE_STATUS, &status);
        if (!status)
        {
            std::string error;
            error.resize(512);
            glGetShaderInfoLog(f_shader, static_cast<int>(error.size()), nullptr,
                const_cast<char*>(error.data()));
            printf("%s\n", error.data());
            RAIL_NEVER(true, "fragment shader compilation failed!")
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
            RAIL_NEVER(true, "shader linkage failed: " + error)
        }
        glDeleteShader(v_shader);
        glDeleteShader(f_shader);
    }

    glGenQueries(1, &query_id);
#endif
#endif
}

#if RAIL_VULKAN_BACKEND
void Graphics_t::createSwapchainAndDependentResources()
{
#if RAIL_ENABLE_GRAPHICS
    owner.lock()->runCallbacks();
    current_swapchain_size = owner.lock()->getSize();
    // create swapchain
    VkSwapchainCreateInfoKHR create_info{};
    create_info.sType            = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    create_info.surface          = static_cast<VkSurfaceKHR>(owner.lock()->getSurface());
    create_info.minImageCount    = 3;
    create_info.imageFormat      = VK_FORMAT_B8G8R8A8_SRGB;
    create_info.imageColorSpace  = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
    create_info.imageArrayLayers = 1;
    create_info.imageUsage       = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    if (getGraphicsQueueFamily() == getPresentQueueFamily())
    {
        create_info.imageSharingMode      = VK_SHARING_MODE_EXCLUSIVE;
        create_info.queueFamilyIndexCount = 0;
        create_info.pQueueFamilyIndices   = nullptr;
    }
    else
    {
        create_info.imageSharingMode      = VK_SHARING_MODE_CONCURRENT;
        create_info.queueFamilyIndexCount = 2;
        const uint32_t queue_indices[2]   = { getGraphicsQueueFamily(), getPresentQueueFamily() };
        create_info.pQueueFamilyIndices   = queue_indices;
    }
    VkSurfaceCapabilitiesKHR capabilities{};
    CHECK_RESULT(vkGetPhysicalDeviceSurfaceCapabilitiesKHR,
        (getPhysicalDevice(), static_cast<VkSurfaceKHR>(owner.lock()->getSurface()), &capabilities))
    create_info.preTransform   = capabilities.currentTransform;
    create_info.compositeAlpha = owner.lock()->hasTransparentFramebuffer()
                                     ? VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR
                                     : VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    create_info.presentMode    = VK_PRESENT_MODE_IMMEDIATE_KHR;
    create_info.clipped        = VK_TRUE;
    create_info.oldSwapchain   = VK_NULL_HANDLE;
    create_info.imageExtent    = { static_cast<uint32_t>(owner.lock()->getSize().x),
        static_cast<uint32_t>(owner.lock()->getSize().y) };
    if (capabilities.currentExtent.width != UINT32_MAX)
    {
        create_info.imageExtent = { capabilities.currentExtent.width, capabilities.currentExtent.height };
    }
    else
    {
        create_info.imageExtent.width =
            rail::max(rail::min(create_info.imageExtent.width, capabilities.maxImageExtent.width),
                capabilities.minImageExtent.width);
        create_info.imageExtent.height =
            rail::max(rail::min(create_info.imageExtent.height, capabilities.maxImageExtent.height),
                capabilities.minImageExtent.height);
    }
    current_swapchain_size = { static_cast<int>(create_info.imageExtent.width),
        static_cast<int>(create_info.imageExtent.height) };
    CHECK_RESULT(vkCreateSwapchainKHR,
        (getDevice(), &create_info, nullptr, reinterpret_cast<VkSwapchainKHR*>(&vk_swapchain)))
    uint32_t image_count = 0;
    CHECK_RESULT(vkGetSwapchainImagesKHR,
        (getDevice(), static_cast<VkSwapchainKHR>(vk_swapchain), &image_count, nullptr))
    vk_swapchain_images.resize(image_count);
    vkGetSwapchainImagesKHR(getDevice(), static_cast<VkSwapchainKHR>(vk_swapchain), &image_count,
        reinterpret_cast<VkImage*>(vk_swapchain_images.data()));
    vk_swapchain_views.resize(image_count);
    for (size_t i = 0; i < vk_swapchain_views.size(); ++i)
    {
        VkImageViewCreateInfo view_create_info{};
        view_create_info.sType                           = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        view_create_info.image                           = static_cast<VkImage>(vk_swapchain_images[i]);
        view_create_info.viewType                        = VK_IMAGE_VIEW_TYPE_2D;
        view_create_info.format                          = VK_FORMAT_B8G8R8A8_SRGB;
        view_create_info.components.r                    = VK_COMPONENT_SWIZZLE_IDENTITY;
        view_create_info.components.g                    = VK_COMPONENT_SWIZZLE_IDENTITY;
        view_create_info.components.b                    = VK_COMPONENT_SWIZZLE_IDENTITY;
        view_create_info.components.a                    = VK_COMPONENT_SWIZZLE_IDENTITY;
        view_create_info.subresourceRange.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT;
        view_create_info.subresourceRange.baseMipLevel   = 0;
        view_create_info.subresourceRange.levelCount     = 1;
        view_create_info.subresourceRange.baseArrayLayer = 0;
        view_create_info.subresourceRange.layerCount     = 1;

        CHECK_RESULT(vkCreateImageView, (getDevice(), &view_create_info, nullptr,
                                            reinterpret_cast<VkImageView*>(&(vk_swapchain_views[i]))))
    }
    VkSemaphoreCreateInfo semaphore_create_info{};
    semaphore_create_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    VkFenceCreateInfo fence_create_info{};
    fence_create_info.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fence_create_info.flags = VK_FENCE_CREATE_SIGNALED_BIT;
    vk_available_semaphores.resize(vk_swapchain_images.size());
    vk_completed_semaphores.resize(vk_swapchain_images.size());
    vk_in_flight_fences.resize(vk_swapchain_images.size());
    for (size_t i = 0; i < vk_swapchain_images.size(); ++i)
    {
        CHECK_RESULT(vkCreateSemaphore, (getDevice(), &semaphore_create_info, nullptr,
                                            reinterpret_cast<VkSemaphore*>(&vk_available_semaphores[i])))
        CHECK_RESULT(vkCreateSemaphore, (getDevice(), &semaphore_create_info, nullptr,
                                            reinterpret_cast<VkSemaphore*>(&vk_completed_semaphores[i])))
        CHECK_RESULT(vkCreateFence,
            (getDevice(), &fence_create_info, nullptr, reinterpret_cast<VkFence*>(&vk_in_flight_fences[i])))
    }

    // create framebuffer
    VkImageCreateInfo image_create_info{};
    image_create_info.sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    image_create_info.imageType     = VK_IMAGE_TYPE_2D;
    image_create_info.extent        = { create_info.imageExtent.width, create_info.imageExtent.height, 1 };
    image_create_info.mipLevels     = 1;
    image_create_info.arrayLayers   = 1;
    image_create_info.format        = VK_FORMAT_D16_UNORM;
    image_create_info.tiling        = VK_IMAGE_TILING_OPTIMAL;
    image_create_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    image_create_info.usage         = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    image_create_info.sharingMode   = VK_SHARING_MODE_EXCLUSIVE;
    image_create_info.samples       = VK_SAMPLE_COUNT_1_BIT;
    CHECK_RESULT(vkCreateImage,
        (getDevice(), &image_create_info, nullptr, reinterpret_cast<VkImage*>(&vk_depth_image)))
    VkMemoryRequirements memory_requirements;
    vkGetImageMemoryRequirements(getDevice(), static_cast<VkImage>(vk_depth_image), &memory_requirements);
    VkMemoryAllocateInfo allocate_info{};
    allocate_info.sType          = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocate_info.allocationSize = memory_requirements.size;
    allocate_info.memoryTypeIndex =
        findMemoryType(memory_requirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    CHECK_RESULT(vkAllocateMemory,
        (getDevice(), &allocate_info, nullptr, reinterpret_cast<VkDeviceMemory*>(&vk_depth_image_memory)))
    CHECK_RESULT(vkBindImageMemory, (getDevice(), static_cast<VkImage>(vk_depth_image),
                                        static_cast<VkDeviceMemory>(vk_depth_image_memory), 0))
    VkImageViewCreateInfo view_create_info{};
    view_create_info.sType                           = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    view_create_info.image                           = static_cast<VkImage>(vk_depth_image);
    view_create_info.viewType                        = VK_IMAGE_VIEW_TYPE_2D;
    view_create_info.format                          = VK_FORMAT_D16_UNORM;
    view_create_info.subresourceRange.aspectMask     = VK_IMAGE_ASPECT_DEPTH_BIT;
    view_create_info.subresourceRange.baseMipLevel   = 0;
    view_create_info.subresourceRange.levelCount     = 1;
    view_create_info.subresourceRange.baseArrayLayer = 0;
    view_create_info.subresourceRange.layerCount     = 1;
    CHECK_RESULT(vkCreateImageView,
        (getDevice(), &view_create_info, nullptr, reinterpret_cast<VkImageView*>(&vk_depth_view)))
    vk_framebuffers.resize(vk_swapchain_images.size());
    for (size_t i = 0; i < vk_framebuffers.size(); ++i)
    {
        std::array<VkImageView, 2> image_attachments;
        image_attachments[0] = static_cast<VkImageView>(vk_swapchain_views[i]);
        image_attachments[1] = static_cast<VkImageView>(vk_depth_view);
        VkFramebufferCreateInfo framebuffer_create_info{};
        framebuffer_create_info.sType           = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        framebuffer_create_info.renderPass      = static_cast<VkRenderPass>(vk_render_pass);
        framebuffer_create_info.attachmentCount = static_cast<uint32_t>(image_attachments.size());
        framebuffer_create_info.pAttachments    = image_attachments.data();
        framebuffer_create_info.width           = create_info.imageExtent.width;
        framebuffer_create_info.height          = create_info.imageExtent.height;
        framebuffer_create_info.layers          = 1;
        CHECK_RESULT(vkCreateFramebuffer, (getDevice(), &framebuffer_create_info, nullptr,
                                              reinterpret_cast<VkFramebuffer*>(&(vk_framebuffers[i]))))
    }
#endif
}

void Graphics_t::destroySwapchain()
{
#if RAIL_ENABLE_GRAPHICS
    vkDeviceWaitIdle(getDevice());
    vkDestroyImage(getDevice(), static_cast<VkImage>(vk_depth_image), nullptr);
    vkDestroyImageView(getDevice(), static_cast<VkImageView>(vk_depth_view), nullptr);
    vkFreeMemory(getDevice(), static_cast<VkDeviceMemory>(vk_depth_image_memory), nullptr);
    for (const auto image_view : vk_swapchain_views)
        vkDestroyImageView(getDevice(), static_cast<VkImageView>(image_view), nullptr);
    vk_swapchain_views.clear();
    for (size_t i = 0; i < vk_available_semaphores.size(); ++i)
    {
        vkDestroySemaphore(getDevice(), static_cast<VkSemaphore>(vk_available_semaphores[i]), nullptr);
        vkDestroySemaphore(getDevice(), static_cast<VkSemaphore>(vk_completed_semaphores[i]), nullptr);
        vkDestroyFence(getDevice(), static_cast<VkFence>(vk_in_flight_fences[i]), nullptr);
    }
    vk_available_semaphores.clear();
    vk_completed_semaphores.clear();
    vk_in_flight_fences.clear();
    vkDestroySwapchainKHR(getDevice(), static_cast<VkSwapchainKHR>(vk_swapchain), nullptr);
    for (size_t i = 0; i < vk_framebuffers.size(); ++i)
    {
        vkDestroyFramebuffer(getDevice(), static_cast<VkFramebuffer>(vk_framebuffers[i]), nullptr);
    }
#endif
}
#endif
