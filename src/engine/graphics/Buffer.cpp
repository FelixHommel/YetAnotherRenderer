#include "Buffer.hpp"
#include "FatalFailure.hpp"
#include "VulkanCheck.hpp"
#include "graphics/Device.hpp"
#include "utility/UniqueHandle.hpp"

#include <vk_mem_alloc.h>
#include <vulkan/vulkan_core.h>

#include <cstddef>
#include <cstring> // For std::memcpy
#include <iterator>

namespace
{

constexpr VmaMemoryUsage toVmaUsage(yar::Buffer::MemoryUsage usage)
{
    switch(usage)
    {
        using enum yar::Buffer::MemoryUsage;

    case HostVisible:
        return VMA_MEMORY_USAGE_AUTO_PREFER_HOST;
    case DeviceLocal:
        return VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
    default:
        return VMA_MEMORY_USAGE_AUTO;
    }
}

constexpr VmaAllocationCreateFlags toVmaFlags(yar::Buffer::MemoryUsage usage)
{
    switch(usage)
    {
        using enum yar::Buffer::MemoryUsage;

    case HostVisible:
        return VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
    default:
        return 0;
    }
}

} // namespace

namespace yar
{

Buffer::Buffer(const Device& device, VkDeviceSize size, VkBufferUsageFlags usage, MemoryUsage memoryUsage)
    : m_device{ device.handle() }, m_size{ size }
{
    VkBufferCreateInfo bufferCI{};
    bufferCI.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferCI.size = size;
    bufferCI.usage = usage;
    bufferCI.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    VmaAllocationCreateInfo allocCI{};
    allocCI.usage = toVmaUsage(memoryUsage);
    allocCI.flags = toVmaFlags(memoryUsage);

    VmaAllocationInfo allocInfo{};

    VkBuffer buffer{ VK_NULL_HANDLE };
    chk(vmaCreateBuffer(device.allocator(), &bufferCI, &allocCI, &buffer, &m_allocation, &allocInfo));
    m_buffer = UniqueVmaBuffer{ buffer, device.allocator(), m_allocation };

    if(allocInfo.pMappedData != nullptr)
        m_mapped = allocInfo.pMappedData;
}

void Buffer::uploadImpl(const void* data, std::size_t bytes, std::size_t offset)
{
    if(m_mapped == nullptr)
        fatal("Only MemoryUsage::HostVisible buffers can be uploaded to directly; use a staging buffer");

    if(offset + bytes > m_size)
        fatal("Buffer is not big enough to store this amount of data");

    auto* destination{ std::next(static_cast<std::byte*>(m_mapped), static_cast<std::ptrdiff_t>(offset)) };
    std::memcpy(destination, data, bytes);
}

} // namespace yar

