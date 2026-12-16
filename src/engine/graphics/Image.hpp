#pragma once

#include "graphics/Device.hpp"
#include "utility/UniqueHandle.hpp"
#include "utility/VmaUniqueHandle.hpp"

#include <vulkan/vulkan_core.h>

namespace yar
{

/// \brief RAII-style abstraction of a \ref VkImage and all its associated data.
class Image
{
public:
    Image() = default;
    Image(
        const Device& device,
        VkImageType type,
        VkFormat format,
        VkExtent3D extent,
        VkImageUsageFlags usage,
        VmaAllocationCreateFlags vmaFlags = 0
    );

    [[nodiscard]] VkImage handle() const noexcept { return m_image.get(); }
    [[nodiscard]] VkImageView view() const noexcept { return m_imageView.get(); }
    [[nodiscard]] VkDescriptorImageInfo descriptorInfo() const noexcept
    {
        return { .sampler = nullptr, .imageView = m_imageView.get(), .imageLayout = VK_IMAGE_LAYOUT_GENERAL };
    }

private:
    VkDevice m_device{ VK_NULL_HANDLE };

    UniqueVmaImage m_image;
    UniqueImageView m_imageView;
};

} // namespace yar

