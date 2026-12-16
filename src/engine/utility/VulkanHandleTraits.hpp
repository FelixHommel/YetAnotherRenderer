#pragma once

#include <vulkan/vulkan_core.h>

namespace yar
{

template<typename Handle>
struct VulkanHandlerTraits;

template<>
struct VulkanHandlerTraits<VkDescriptorPool>
{
    static constexpr auto destroy = vkDestroyDescriptorPool;
};

template<>
struct VulkanHandlerTraits<VkDescriptorSetLayout>
{
    static constexpr auto destroy = vkDestroyDescriptorSetLayout;
};

template<>
struct VulkanHandlerTraits<VkPipelineLayout>
{
    static constexpr auto destroy = vkDestroyPipelineLayout;
};

template<>
struct VulkanHandlerTraits<VkPipeline>
{
    static constexpr auto destroy = vkDestroyPipeline;
};

template<>
struct VulkanHandlerTraits<VkShaderModule>
{
    static constexpr auto destroy = vkDestroyShaderModule;
};

template<>
struct VulkanHandlerTraits<VkImage>
{
    static constexpr auto destroy = vkDestroyImage;
};

template<>
struct VulkanHandlerTraits<VkImageView>
{
    static constexpr auto destroy = vkDestroyImageView;
};

template<>
struct VulkanHandlerTraits<VkBuffer>
{
    static constexpr auto destroy = vkDestroyBuffer;
};

template<>
struct VulkanHandlerTraits<VkDeviceMemory>
{
    static constexpr auto destroy = vkFreeMemory;
};

} // namespace yar

