#pragma once

#include "graphics/Device.hpp"
#include "graphics/Surface.hpp"

#include <vulkan/vulkan_core.h>

#include <cstdint>
#include <vector>

namespace yar
{

class Swapchain
{
public:
    enum class Status : std::uint8_t
    {
        Ok,
        Suboptimal,
        OutOfDate
    };

    struct Acquired
    {
        std::uint32_t imageIndex;
        Status status;
    };

    Swapchain(const Device& device, const Surface& surface, VkExtent2D framebufferExtent);
    ~Swapchain();

    Swapchain(const Swapchain&) = delete;
    Swapchain& operator=(const Swapchain&) = delete;
    Swapchain(Swapchain&& other) noexcept;
    Swapchain& operator=(Swapchain&& other) noexcept;

    void recreate(VkExtent2D framebufferExtent);

    [[nodiscard]] Acquired acquire(VkSemaphore signalWhenReady);

    [[nodiscard]] Status present(std::uint32_t imageIndex);

    [[nodiscard]] VkImage image(std::uint32_t index) const { return m_images.at(index); }
    [[nodiscard]] VkSemaphore renderFinishedSemaphore(std::uint32_t index) const { return m_renderFinished.at(index); }
    [[nodiscard]] VkFormat format() const noexcept { return m_format; }
    [[nodiscard]] VkExtent2D extent() const noexcept { return m_extent; }

private:
    VkDevice m_device{ VK_NULL_HANDLE };
    VkPhysicalDevice m_physicalDevice{ VK_NULL_HANDLE };
    VkQueue m_queue{ VK_NULL_HANDLE };
    VkSurfaceKHR m_surface{ VK_NULL_HANDLE };

    VkSwapchainKHR m_swapchain{ VK_NULL_HANDLE };
    VkFormat m_format{ VK_FORMAT_UNDEFINED };
    VkExtent2D m_extent{};
    std::vector<VkImage> m_images;
    std::vector<VkSemaphore> m_renderFinished;

    void create(VkExtent2D framebufferExtent);

    void destroySemaphores();
    void destroy();
};

} // namespace yar

