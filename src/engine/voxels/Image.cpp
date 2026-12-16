#include "Image.hpp"
#include "VulkanCheck.hpp"
#include "graphics/Device.hpp"

#include <vulkan/vulkan_core.h>

#include <utility>

namespace yar
{

Image Image::create(const Device& device, VkImageType type, VkFormat format, VkExtent3D extent, VkImageUsageFlags usage)
{
    return { device, type, format, extent, usage };
}

Image::~Image()
{
    destroy();
}

Image::Image(Image&& other) noexcept
    : m_device{ std::exchange(other.m_device, VK_NULL_HANDLE) }
    , m_image{ std::exchange(other.m_image, VK_NULL_HANDLE) }
    , m_memory{ std::exchange(other.m_memory, VK_NULL_HANDLE) }
    , m_imageView{ std::exchange(other.m_imageView, VK_NULL_HANDLE) }
{}

Image& Image::operator=(Image&& other) noexcept
{
    if(this == &other)
        return *this;

    destroy();

    m_device = std::exchange(other.m_device, VK_NULL_HANDLE);
    m_image = std::exchange(other.m_image, VK_NULL_HANDLE);
    m_memory = std::exchange(other.m_memory, VK_NULL_HANDLE);
    m_imageView = std::exchange(other.m_imageView, VK_NULL_HANDLE);

    return *this;
}

Image::Image(const Device& device, VkImageType type, VkFormat format, VkExtent3D extent, VkImageUsageFlags usage)
    : m_device{ device.handle() }
{
    VkImageCreateInfo imageCI{};
    imageCI.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    imageCI.imageType = type;
    imageCI.format = format;
    imageCI.extent = extent;
    imageCI.mipLevels = 1;
    imageCI.arrayLayers = 1;
    imageCI.samples = VK_SAMPLE_COUNT_1_BIT;
    imageCI.tiling = VK_IMAGE_TILING_OPTIMAL;
    imageCI.usage = usage;
    imageCI.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    imageCI.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    chk(vkCreateImage(m_device, &imageCI, nullptr, &m_image));

    VkMemoryRequirements memRequirements;
    vkGetImageMemoryRequirements(m_device, m_image, &memRequirements);

    VkMemoryAllocateInfo memAI{};
    memAI.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    memAI.allocationSize = memRequirements.size;
    memAI.memoryTypeIndex = device.findMemoryType(memRequirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    chk(vkAllocateMemory(m_device, &memAI, nullptr, &m_memory));
    chk(vkBindImageMemory(m_device, m_image, m_memory, 0));

    VkImageViewCreateInfo imageViewCI{};
    imageViewCI.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    imageViewCI.image = m_image;
    imageViewCI.viewType = (type == VK_IMAGE_TYPE_3D) ? VK_IMAGE_VIEW_TYPE_3D : VK_IMAGE_VIEW_TYPE_2D;
    imageViewCI.format = format;
    imageViewCI.subresourceRange = {
        .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
        .baseMipLevel = 0,
        .levelCount = 1,
        .baseArrayLayer = 0,
        .layerCount = 1,
    };
    chk(vkCreateImageView(m_device, &imageViewCI, nullptr, &m_imageView));
}

void Image::destroy()
{
    if(m_device == VK_NULL_HANDLE)
        return;

    vkDestroyImageView(m_device, m_imageView, nullptr);
    vkDestroyImage(m_device, m_image, nullptr);
    vkFreeMemory(m_device, m_memory, nullptr);
}

} // namespace yar

