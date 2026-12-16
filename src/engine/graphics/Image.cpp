#include "Image.hpp"
#include "VulkanCheck.hpp"
#include "graphics/Device.hpp"
#include "utility/UniqueHandle.hpp"
#include "utility/VmaUniqueHandle.hpp"

#include <vulkan/vulkan_core.h>

namespace yar
{

Image::Image(
    const Device& device,
    VkImageType type,
    VkFormat format,
    VkExtent3D extent,
    VkImageUsageFlags usage,
    VmaAllocationCreateFlags vmaFlags
)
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

    VmaAllocationCreateInfo allocCI{};
    allocCI.usage = VMA_MEMORY_USAGE_AUTO;
    allocCI.flags = vmaFlags;

    VkImage image{ VK_NULL_HANDLE };
    VmaAllocation allocation{ VK_NULL_HANDLE };
    chk(vmaCreateImage(device.allocator(), &imageCI, &allocCI, &image, &allocation, nullptr));
    m_image = UniqueVmaImage{ device.allocator(), image, allocation };

    VkImageViewCreateInfo imageViewCI{};
    imageViewCI.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    imageViewCI.image = m_image.get();
    imageViewCI.viewType = (type == VK_IMAGE_TYPE_3D) ? VK_IMAGE_VIEW_TYPE_3D : VK_IMAGE_VIEW_TYPE_2D;
    imageViewCI.format = format;
    imageViewCI.subresourceRange = {
        .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
        .baseMipLevel = 0,
        .levelCount = 1,
        .baseArrayLayer = 0,
        .layerCount = 1,
    };

    VkImageView imageView{ VK_NULL_HANDLE };
    chk(vkCreateImageView(m_device, &imageViewCI, nullptr, &imageView));
    m_imageView = UniqueImageView{ m_device, imageView };
}

} // namespace yar

