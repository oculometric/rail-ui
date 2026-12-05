#pragma once

#if RGK_VULKAN_BACKEND

#include <vulkan/vulkan.h>

namespace rgk
{

#define CHECK_RESULT(call, args)                                                               \
    {                                                                                          \
        VkResult _result = call args;                                                          \
        if (_result != VK_SUCCESS)                                                             \
        {                                                                                      \
            RGK_NEVER(true, #call " failed with error " + vk::to_string((vk::Result)_result)); \
        }                                                                                      \
    }

VkInstance& getInstance();
VkPhysicalDevice& getPhysicalDevice();
uint32_t& getGraphicsQueueFamily();
uint32_t& getPresentQueueFamily();
VkDevice& getDevice();
VkQueue& getGraphicsQueue();
VkQueue& getPresentQueue();

inline uint32_t findMemoryType(uint32_t type_bits, VkMemoryPropertyFlags target_props)
{
    VkPhysicalDeviceMemoryProperties memory_properties;
    vkGetPhysicalDeviceMemoryProperties(getPhysicalDevice(), &memory_properties);
    for (uint32_t i = 0; i < memory_properties.memoryTypeCount; i++)
    {
        if ((type_bits & (1 << i)) &&
            (memory_properties.memoryTypes[i].propertyFlags & target_props) == target_props)
        {
            return i;
        }
    }
    return 0;
}

} // namespace rgk

#endif
