#pragma once

#include <vulkan/vulkan_core.h>

#include <utility>

namespace yar
{

/// \brief Owns and manages a Vulkan object and disposes of it once \ref UniqueHandle goes out of scope.
///
/// \tparam Handle The Vulkan object that is managed by the \ref UniqueHandle
template<typename Handle, auto Destroy>
class UniqueHandle
{
public:
    UniqueHandle() = default;
    UniqueHandle(VkDevice device, Handle handle) noexcept : m_device{ device }, m_handle{ handle } {}
    ~UniqueHandle() { reset(); }

    UniqueHandle(const UniqueHandle&) = delete;
    UniqueHandle& operator=(const UniqueHandle&) = delete;

    UniqueHandle(UniqueHandle&& other) noexcept
        : m_device{ std::exchange(other.m_device, VK_NULL_HANDLE) }
        , m_handle{ std::exchange(other.m_handle, VK_NULL_HANDLE) }
    {}
    UniqueHandle& operator=(UniqueHandle&& other) noexcept
    {
        if(this == &other)
            return *this;

        reset();

        m_device = std::exchange(other.m_device, VK_NULL_HANDLE);
        m_handle = std::exchange(other.m_handle, VK_NULL_HANDLE);

        return *this;
    }

    [[nodiscard]] Handle get() const noexcept { return m_handle; }
    [[nodiscard]] explicit operator bool() const noexcept { return m_handle != VK_NULL_HANDLE; }

    void reset() noexcept
    {
        if(m_device == VK_NULL_HANDLE || m_handle == VK_NULL_HANDLE)
            return;

        Destroy(m_device, m_handle, nullptr);

        m_handle = VK_NULL_HANDLE;
    }

private:
    VkDevice m_device{ VK_NULL_HANDLE };
    Handle m_handle{ VK_NULL_HANDLE };
};

using UniqueDescriptorPool = UniqueHandle<VkDescriptorPool, vkDestroyDescriptorPool>;
using UniqueSetLayout = UniqueHandle<VkDescriptorSetLayout, vkDestroyDescriptorSetLayout>;
using UniquePipelineLayout = UniqueHandle<VkPipelineLayout, vkDestroyPipelineLayout>;
using UniquePipeline = UniqueHandle<VkPipeline, vkDestroyPipeline>;
using UniqueShaderModule = UniqueHandle<VkShaderModule, vkDestroyShaderModule>;
using UniqueImage = UniqueHandle<VkImage, vkDestroyImage>;
using UniqueImageView = UniqueHandle<VkImageView, vkDestroyImageView>;
using UniqueBuffer = UniqueHandle<VkBuffer, vkDestroyBuffer>;
using UniqueDeviceMemory = UniqueHandle<VkDeviceMemory, vkFreeMemory>;
using UniqueCommandPool = UniqueHandle<VkCommandPool, vkDestroyCommandPool>;
using UniqueSemaphore = UniqueHandle<VkSemaphore, vkDestroySemaphore>;
using UniqueFence = UniqueHandle<VkFence, vkDestroyFence>;
using UniqueQueryPool = UniqueHandle<VkQueryPool, vkDestroyQueryPool>;

} // namespace yar

