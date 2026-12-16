#include "Buffer.hpp"
#include "FatalFailure.hpp"
#include "VulkanCheck.hpp"
#include "graphics/Device.hpp"
#include "utility/UniqueHandle.hpp"

#include <vulkan/vulkan_core.h>

#include <cstddef>
#include <cstring> // For std::memcpy
#include <iterator>

namespace
{

constexpr VkMemoryPropertyFlags requiredProperties(yar::Buffer::MemoryUsage usage)
{
    using enum yar::Buffer::MemoryUsage;

    if(usage == HostVisible)
        return VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

    return VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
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

    VkBuffer buffer{ VK_NULL_HANDLE };
    chk(vkCreateBuffer(m_device, &bufferCI, nullptr, &buffer));
    m_buffer = UniqueBuffer{ m_device, buffer };

    VkMemoryRequirements memRequirements;
    vkGetBufferMemoryRequirements(m_device, m_buffer.get(), &memRequirements);

    VkMemoryAllocateInfo memoryAI{};
    memoryAI.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    memoryAI.allocationSize = memRequirements.size;
    memoryAI.memoryTypeIndex = device.findMemoryType(memRequirements.memoryTypeBits, ::requiredProperties(memoryUsage));

    VkDeviceMemory memory{ VK_NULL_HANDLE };
    chk(vkAllocateMemory(m_device, &memoryAI, nullptr, &memory));
    m_memory = UniqueDeviceMemory{ m_device, memory };

    chk(vkBindBufferMemory(m_device, m_buffer.get(), m_memory.get(), 0));

    if(memoryUsage == MemoryUsage::HostVisible)
        chk(vkMapMemory(m_device, m_memory.get(), 0, VK_WHOLE_SIZE, 0, &m_mapped));
}

void Buffer::uploadImpl(const void* data, std::size_t bytes, std::size_t offset)
{
    if(bytes + offset > m_size)
        fatal("Buffer is not big enough to store this amount of data");

    if(m_mapped == nullptr)
        fatal("Buffer is located in non host-visible memory; Data cannot be uploaded to it");

    if(offset != 0)
    {
        auto* memOffset{ std::next(static_cast<std::byte*>(m_mapped), static_cast<std::ptrdiff_t>(offset)) };
        std::memcpy(memOffset, data, bytes);
    }
    else [[likely]]
        std::memcpy(m_mapped, data, bytes);
}

} // namespace yar

