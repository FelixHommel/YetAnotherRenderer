#include "Buffer.hpp"
#include "VulkanCheck.hpp"
#include "graphics/Device.hpp"

#include <vulkan/vulkan_core.h>

#include <cstring> // For std::memcpy
#include <utility>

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

Buffer::~Buffer()
{
    destroy();
}

Buffer::Buffer(Buffer&& other) noexcept
    : m_device{ std::exchange(other.m_device, VK_NULL_HANDLE) }
    , m_buffer{ std::exchange(other.m_buffer, VK_NULL_HANDLE) }
    , m_memory{ std::exchange(other.m_memory, VK_NULL_HANDLE) }
    , m_mapping{ std::exchange(other.m_mapping, {}) }
{}

Buffer& Buffer::operator=(Buffer&& other) noexcept
{
    if(this == &other)
        return *this;

    destroy();

    m_device = std::exchange(other.m_device, VK_NULL_HANDLE);
    m_buffer = std::exchange(other.m_buffer, VK_NULL_HANDLE);
    m_memory = std::exchange(other.m_memory, VK_NULL_HANDLE);
    m_mapping = std::exchange(other.m_mapping, {});

    return *this;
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
    chk(vkCreateBuffer(m_device, &bufferCI, nullptr, &m_buffer));

    VkMemoryRequirements memRequirements;
    vkGetBufferMemoryRequirements(m_device, m_buffer, &memRequirements);

    VkMemoryAllocateInfo memoryAI{};
    memoryAI.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    memoryAI.allocationSize = memRequirements.size;
    memoryAI.memoryTypeIndex = device.findMemoryType(memRequirements.memoryTypeBits, properties);
    chk(vkAllocateMemory(m_device, &memoryAI, nullptr, &m_memory));
    chk(vkBindBufferMemory(m_device, m_buffer, m_memory, 0));

    if(mappingState == MappingState::Mapped)
        map();
}

void Buffer::destroy()
{
    if(m_device == VK_NULL_HANDLE)
        return;

    unmap();

    vkDestroyBuffer(m_device, m_buffer, nullptr);
    vkFreeMemory(m_device, m_memory, nullptr);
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

