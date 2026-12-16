#include "Buffer.hpp"
#include "VulkanCheck.hpp"
#include "graphics/Device.hpp"
#include "utility/UniqueHandle.hpp"

#include <vulkan/vulkan_core.h>

#include <cstring> // For std::memcpy

namespace yar
{

Buffer Buffer::create(
    const Device& device,
    VkDeviceSize size,
    VkBufferUsageFlags usage,
    VkMemoryPropertyFlags properties,
    MappingState mappingState
)
{
    return { device, size, usage, properties, mappingState };
}

void Buffer::map()
{
    if(m_mapping.state == MappingState::Mapped)
        return;

    chk(vkMapMemory(m_device, m_memory, 0, VK_WHOLE_SIZE, 0, &m_mapping.mappedData));
    m_mapping.state = MappingState::Mapped;
}

void Buffer::unmap()
{
    if(m_mapping.state == MappingState::Unmapped)
        return;

    vkUnmapMemory(m_device, m_memory);
    m_mapping.state = MappingState::Unmapped;
}

Buffer::Buffer(
    const Device& device,
    VkDeviceSize size,
    VkBufferUsageFlags usage,
    VkMemoryPropertyFlags properties,
    MappingState mappingState
)
    : m_device{ device.handle() }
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
    memoryAI.memoryTypeIndex = device.findMemoryType(memRequirements.memoryTypeBits, properties);

    if(mappingState == MappingState::Mapped)
        map();

    VkDeviceMemory memory{ VK_NULL_HANDLE };
    chk(vkAllocateMemory(m_device, &memoryAI, nullptr, &memory));
    m_memory = UniqueDeviceMemory{ m_device, memory };

    chk(vkBindBufferMemory(m_device, m_buffer.get(), m_memory.get(), 0));

}

void Buffer::uploadImpl(const void* data, std::size_t size)
{
    bool wasMapped{ false };
    if(m_mapping.state == MappingState::Unmapped)
    {
        map();
        wasMapped = true;
    };

    std::memcpy(m_mapping.mappedData, data, size);

    if(wasMapped)
        unmap();
}

} // namespace yar

