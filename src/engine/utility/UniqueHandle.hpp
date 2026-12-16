#pragma once

#include "utility/VmaDeleter.hpp"
#include "utility/VulkanDeleter.hpp"

#include <vulkan/vulkan_core.h>

#include <utility>

namespace yar
{

/// \brief Owns and manages a Vulkan object and disposes of it once \ref UniqueHandle goes out of scope.
///
/// \tparam Handle The Vulkan object that is managed by the \ref UniqueHandle
/// \tparam Deleter The destruction behavior that is used to dispose of the \p Handle
template<typename Handle, typename Deleter = VulkanDeleter<Handle>>
class UniqueHandle
{
public:
    UniqueHandle() = default;
    UniqueHandle(Handle handle, Deleter deleter) noexcept : m_handle{ handle }, m_deleter{ std::move(deleter) } {}
    template<typename... Args>
    explicit UniqueHandle(Handle handle, Args&&... args) : m_handle{ handle }, m_deleter{ std::forward<Args>(args)... }
    {}
    ~UniqueHandle() { reset(); }

    UniqueHandle(const UniqueHandle&) = delete;
    UniqueHandle& operator=(const UniqueHandle&) = delete;

    UniqueHandle(UniqueHandle&& other) noexcept
        : m_handle{ std::exchange(other.m_handle, VK_NULL_HANDLE) }, m_deleter{ std::move(other.m_deleter) }
    {}
    UniqueHandle& operator=(UniqueHandle&& other) noexcept
    {
        if(this == &other)
            return *this;

        reset();

        m_handle = std::exchange(other.m_handle, VK_NULL_HANDLE);
        m_deleter = std::move(other.m_deleter);

        return *this;
    }

    [[nodiscard]] Handle get() const noexcept { return m_handle; }
    [[nodiscard]] explicit operator bool() const noexcept { return m_handle != VK_NULL_HANDLE; }

    void reset() noexcept
    {
        if(m_handle == VK_NULL_HANDLE)
            return;

        m_deleter(m_handle);
        m_handle = VK_NULL_HANDLE;
    }

private:
    Handle m_handle{ VK_NULL_HANDLE };
    [[no_unique_address]] Deleter m_deleter{};
};

using UniqueDescriptorPool = UniqueHandle<VkDescriptorPool>;
using UniqueSetLayout = UniqueHandle<VkDescriptorSetLayout>;
using UniquePipelineLayout = UniqueHandle<VkPipelineLayout>;
using UniquePipeline = UniqueHandle<VkPipeline>;
using UniqueShaderModule = UniqueHandle<VkShaderModule>;
using UniqueImage = UniqueHandle<VkImage>;
using UniqueImageView = UniqueHandle<VkImageView>;
using UniqueBuffer = UniqueHandle<VkBuffer>;
using UniqueDeviceMemory = UniqueHandle<VkDeviceMemory>;
using UniqueVmaBuffer = UniqueHandle<VkBuffer, VmaDeleter<vmaDestroyBuffer>>;
using UniqueVmaImage = UniqueHandle<VkImage, VmaDeleter<vmaDestroyImage>>;

} // namespace yar

