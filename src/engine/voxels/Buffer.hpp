#pragma once

#include "graphics/Device.hpp"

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
    /// \brief Describe the current state of the memory mapping between CPU and GPU.
    enum class MappingState : std::uint8_t
    {
        Mapped,
        Unmapped
    };

    [[nodiscard]] static Buffer create(
        const Device& device,
        VkDeviceSize size,
        VkBufferUsageFlags usage,
        VkMemoryPropertyFlags properties,
        MappingState mappingState = MappingState::Mapped
    );

    Buffer() = default;
    ~Buffer();

    Buffer(const Buffer&) = delete;
    Buffer& operator=(const Buffer&) = delete;

    Buffer(Buffer&& other) noexcept;
    Buffer& operator=(Buffer&& other) noexcept;

    [[nodiscard]] VkBuffer handle() const noexcept { return m_buffer; }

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
    struct Mapping
    {
        MappingState state{ MappingState::Unmapped };
        void* mappedData{ nullptr };
    };

    Buffer(
        const Device& device,
        VkDeviceSize size,
        VkBufferUsageFlags usage,
        VkMemoryPropertyFlags properties,
        MappingState mappingState
    );

    VkDevice m_device{ VK_NULL_HANDLE };

    VkBuffer m_buffer{ VK_NULL_HANDLE };
    VkDeviceMemory m_memory{ VK_NULL_HANDLE };
    Mapping m_mapping;

    void destroy();

    void uploadImpl(const void* data, std::size_t size);
};

} // namespace yar

