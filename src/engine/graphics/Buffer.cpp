#include "Buffer.hpp"
#include "FatalFailure.hpp"
#include "VulkanCheck.hpp"
#include "graphics/Device.hpp"
#include "utility/VmaUniqueHandle.hpp"

#include <vk_mem_alloc.h>
#include <vulkan/vulkan_core.h>

namespace
{

constexpr VmaMemoryUsage toVmaUsage(yar::Buffer::MemoryUsage usage)
{
    switch(usage)
    {
        using enum yar::Buffer::MemoryUsage;

    case DeviceLocal:
        return VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
    case HostVisible:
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

    VkBuffer buffer{ VK_NULL_HANDLE };
    VmaAllocation allocation{ VK_NULL_HANDLE };
    chk(vmaCreateBuffer(device.allocator(), &bufferCI, &allocCI, &buffer, &allocation, nullptr));
    m_buffer = UniqueVmaBuffer{ device.allocator(), buffer, allocation };
}

void Buffer::uploadImpl(const void* data, VkDeviceSize bytes, VkDeviceSize offset)
{
    if(!m_buffer)
        fatal("Cannot upload to an empty buffer");

    if(offset + bytes > m_size)
        fatal("Buffer is not big enough to store this amount of data");

    chk(vmaCopyMemoryToAllocation(m_buffer.allocator(), data, m_buffer.allocation(), offset, bytes));
}

} // namespace yar

