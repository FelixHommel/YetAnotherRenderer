#pragma once

#include "graphics/Device.hpp"

#include <vulkan/vulkan_core.h>

namespace yar
{

/// \brief RAII-style abstraction of a \ref VkImage and all its associated data.
class Image
{
public:
    static Image create(
        const Device& device, VkImageType type, VkFormat format, VkExtent3D extent, VkImageUsageFlags usage
    );

    Image() = default;
    ~Image();

    Image(const Image&) = delete;
    Image& operator=(const Image&) = delete;

    Image(Image&& other) noexcept;
    Image& operator=(Image&& other) noexcept;

    [[nodiscard]] VkImage handle() const noexcept { return m_image; }
    [[nodiscard]] VkImageView view() const noexcept { return m_imageView; }

private:
    Image(const Device& device, VkImageType type, VkFormat format, VkExtent3D extent, VkImageUsageFlags usage);

    VkDevice m_device{ VK_NULL_HANDLE };

    VkImage m_image{ VK_NULL_HANDLE };
    VkDeviceMemory m_memory{ VK_NULL_HANDLE };
    VkImageView m_imageView{ VK_NULL_HANDLE };

    void destroy();
};

} // namespace yar

