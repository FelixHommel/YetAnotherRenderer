#pragma once

#include <vk_mem_alloc.h>
#include <vulkan/vulkan_core.h>

#include <utility>

namespace yar
{

/// \brief Owns and manages a VMA allocated object and disposes of it once \ref VmaUniqueHandle goes out of scope.
template<typename Handle, auto Destroy>
class VmaUniqueHandle
{
public:
    VmaUniqueHandle() = default;
    VmaUniqueHandle(VmaAllocator allocator, Handle handle, VmaAllocation allocation) noexcept
        : m_allocator{ allocator }, m_handle{ handle }, m_allocation{ allocation }
    {}
    ~VmaUniqueHandle() { reset(); }

    VmaUniqueHandle(const VmaUniqueHandle&) = delete;
    VmaUniqueHandle& operator=(const VmaUniqueHandle&) = delete;

    VmaUniqueHandle(VmaUniqueHandle&& other) noexcept
        : m_allocator{ std::exchange(other.m_allocator, VK_NULL_HANDLE) }
        , m_handle{ std::exchange(other.m_handle, VK_NULL_HANDLE) }
        , m_allocation{ std::exchange(other.m_allocation, VK_NULL_HANDLE) }
    {}
    VmaUniqueHandle& operator=(VmaUniqueHandle&& other) noexcept
    {
        if(this == &other)
            return *this;

        reset();

        m_allocator = std::exchange(other.m_allocator, VK_NULL_HANDLE);
        m_handle = std::exchange(other.m_handle, VK_NULL_HANDLE);
        m_allocation = std::exchange(other.m_allocation, VK_NULL_HANDLE);

        return *this;
    }

    [[nodiscard]] VmaAllocator allocator() const noexcept { return m_allocator; }
    [[nodiscard]] Handle get() const noexcept { return m_handle; }
    [[nodiscard]] VmaAllocation allocation() const noexcept { return m_allocation; }
    [[nodiscard]] explicit operator bool() const noexcept { return m_handle != VK_NULL_HANDLE; }

    void reset() noexcept
    {
        if(m_handle == VK_NULL_HANDLE)
            return;

        Destroy(m_allocator, m_handle, m_allocation);

        m_handle = VK_NULL_HANDLE;
        m_allocation = VK_NULL_HANDLE;
    }

private:
    VmaAllocator m_allocator{ VK_NULL_HANDLE };
    Handle m_handle{ VK_NULL_HANDLE };
    VmaAllocation m_allocation{ VK_NULL_HANDLE };
};

using UniqueVmaBuffer = VmaUniqueHandle<VkBuffer, vmaDestroyBuffer>;
using UniqueVmaImage = VmaUniqueHandle<VkImage, vmaDestroyImage>;

} // namespace yar

