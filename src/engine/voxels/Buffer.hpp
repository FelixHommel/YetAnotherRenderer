#pragma once

#include "graphics/Device.hpp"
#include "utility/UniqueHandle.hpp"

#include <vulkan/vulkan_core.h>

#include <cstdint>
#include <ranges>
#include <type_traits>

namespace yar
{

/// \brief RAII-style wrapper for \ref VkBuffer objects.
class Buffer
{
public:
    enum class MemoryUsage : std::uint8_t
    {
        DeviceLocal,
        HostVisible
    };

    Buffer() = default;
    Buffer(
        const Device& device,
        VkDeviceSize size,
        VkBufferUsageFlags usage,
        VkMemoryPropertyFlags properties,
        MemoryUsage memoryUsage
    );

    [[nodiscard]] VkBuffer handle() const noexcept { return m_buffer.get(); }

    void map();
    void unmap();

    template<typename T>
        requires std::is_trivially_copyable_v<T> && (!std::ranges::range<T>)
    void upload(const T& data)
    {
        uploadImpl(&data, sizeof(T));
    }

    template<std::ranges::contiguous_range R>
        requires std::ranges::sized_range<R> && std::is_trivially_copyable_v<std::ranges::range_value_t<R>>
    void upload(const R& range)
    {
        uploadImpl(std::ranges::data(range), std::ranges::size(range) * sizeof(std::ranges::range_value_t<R>));
    }

private:
    VkDevice m_device{ VK_NULL_HANDLE };

    VkDeviceSize m_size{ 0 };
    void* m_mapped{ nullptr };
    UniqueDeviceMemory m_memory;
    UniqueBuffer m_buffer;

    void uploadImpl(const void* data, std::size_t size);
};

} // namespace yar

