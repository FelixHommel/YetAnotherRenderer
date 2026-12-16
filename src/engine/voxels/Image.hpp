#pragma once

#include "graphics/Device.hpp"

#include <vulkan/vulkan_core.h>

namespace yar
{


class Image
{
public:
    ~Image();

    Image(const Image&) = delete;
    Image& operator=(const Image&) = delete;
    Image(Image&& other) noexcept;
    Image& operator=(Image&& other) noexcept;

    static Image create(
        const Device& device, VkImageType type, VkFormat format, VkExtent3D extent, VkImageUsageFlags usage
    );

    [[nodiscard]] VkImage handle() const noexcept { return m_image; }
    [[nodiscard]] VkImageView view() const noexcept { return m_imageView; }

private:
    VkDevice m_device{ VK_NULL_HANDLE };

    VkImage m_image{ VK_NULL_HANDLE };
    VkDeviceMemory m_memory{ VK_NULL_HANDLE };
    VkImageView m_imageView{ VK_NULL_HANDLE };

    Image(const Device& device, VkImageType type, VkFormat format, VkExtent3D extent, VkImageUsageFlags usage);

    void destroy();
};

} // namespace yar

