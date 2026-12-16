#pragma once

#include "graphics/Device.hpp"
#include "utility/UniqueHandle.hpp"

#include <vulkan/vulkan_core.h>

#include <cstddef>
#include <cstdint>
#include <ranges>
#include <type_traits>

namespace yar
{

/// \brief RAII-style wrapper for \ref VkBuffer objects.
class Buffer
{
public:
    /// \brief Who accesses the memory of the buffer.
    enum class MemoryUsage : std::uint8_t
    {
        DeviceLocal, ///< GPU-only memory. Filled via staging buffer.
        HostVisible  ///< CPU-Writeable memory. Coherent and persistently mapped.
    };

    Buffer() = default;
    Buffer(const Device& device, VkDeviceSize size, VkBufferUsageFlags usage, MemoryUsage memoryUsage);

    [[nodiscard]] VkBuffer handle() const noexcept { return m_buffer.get(); }

    template<typename T>
        requires std::is_trivially_copyable_v<T> && (!std::ranges::range<T>)
    void upload(const T& data, std::size_t offset = 0)
    {
        uploadImpl(&data, sizeof(T), offset);
    }

    template<std::ranges::contiguous_range R>
        requires std::ranges::sized_range<R> && std::is_trivially_copyable_v<std::ranges::range_value_t<R>>
    void upload(const R& range, std::size_t offset = 0)
    {
        uploadImpl(std::ranges::data(range), std::ranges::size(range) * sizeof(std::ranges::range_value_t<R>), offset);
    }

private:
    VkDevice m_device{ VK_NULL_HANDLE };

    VkDeviceSize m_size{ 0 };
    void* m_mapped{ nullptr };
    VmaAllocation m_allocation{ VK_NULL_HANDLE };
    UniqueVmaBuffer m_buffer;

    void uploadImpl(const void* data, std::size_t bytes, std::size_t offset);
};

} // namespace yar

