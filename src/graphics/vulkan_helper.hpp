#pragma once

#if RGK_VULKAN_BACKEND

#include <vulkan/vulkan.h>

#define CHECK_RESULT(call, args)                                                               \
    {                                                                                          \
        VkResult _result = call args;                                                          \
        if (_result != VK_SUCCESS)                                                             \
        {                                                                                      \
            RGK_NEVER(true, #call " failed with error " + vk::to_string((vk::Result)_result)); \
        }                                                                                      \
    }

// TODO: uh these can't go here like this
static VkInstance vk_instance              = VK_NULL_HANDLE;
static VkSurfaceKHR vk_surface             = VK_NULL_HANDLE;
static VkPhysicalDevice vk_physical_device = VK_NULL_HANDLE;
static uint32_t vk_graphics_queue_family   = 0;
static uint32_t vk_present_queue_family    = 0;
static VkDevice vk_device                  = VK_NULL_HANDLE;
static VkQueue vk_graphics_queue           = VK_NULL_HANDLE;
static VkQueue vk_present_queue            = VK_NULL_HANDLE;

#endif
