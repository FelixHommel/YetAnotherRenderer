#include "Swapchain.hpp"
#include "FatalFailure.hpp"
#include "VulkanCheck.hpp"
#include "graphics/Device.hpp"
#include "graphics/Surface.hpp"

#include <spdlog/spdlog.h>
#include <vulkan/vulkan_core.h>

#include <algorithm>
#include <cstdint>
#include <limits>
#include <string_view>
#include <utility>
#include <vector>

namespace
{

VkSurfaceFormatKHR chooseSurfaceFormat(VkPhysicalDevice physicalDevice, VkSurfaceKHR surface)
{
    std::uint32_t count{ 0 };
    vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &count, nullptr);
    std::vector<VkSurfaceFormatKHR> formats(count);
    vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &count, formats.data());

    if(formats.empty())
        yar::fatal("surface does not report any formats");

    for(const auto& format : formats)
    {
        if((format.format == VK_FORMAT_B8G8R8A8_SRGB || format.format == VK_FORMAT_R8G8B8A8_SRGB)
           && format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
        {
            return format;
        }
    }

    return formats.front();
}

VkExtent2D chooseExtent(const VkSurfaceCapabilitiesKHR& capabilities, VkExtent2D framebufferExtent)
{
    if(capabilities.currentExtent.width != std::numeric_limits<std::uint32_t>::max())
        return capabilities.currentExtent;

    return {
        .width
        = std::clamp(framebufferExtent.width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width),
        .height
        = std::clamp(framebufferExtent.height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height),
    };
}

yar::Swapchain::Status toStatus(VkResult result, std::string_view failureMessage)
{
    switch(result)
    {
        using enum yar::Swapchain::Status;

    case VK_SUCCESS:
        return Ok;
    case VK_SUBOPTIMAL_KHR:
        return Suboptimal;
    case VK_ERROR_OUT_OF_DATE_KHR:
        return OutOfDate;
    default:
        yar::fatal(failureMessage);
    }
}

} // namespace

namespace yar
{

Swapchain::Swapchain(const Device& device, const Surface& surface, VkExtent2D framebufferExtent)
    : m_device{ device.handle() }
    , m_physicalDevice{ device.physicalDevice() }
    , m_queue{ device.queue() }
    , m_surface{ surface.handle() }
{
    create(framebufferExtent);

    spdlog::trace("Successfully created a swapchain");
}

Swapchain::~Swapchain()
{
    destroy();
}

Swapchain::Swapchain(Swapchain&& other) noexcept
    : m_device{ std::exchange(other.m_device, VK_NULL_HANDLE) }
    , m_physicalDevice{ std::exchange(other.m_physicalDevice, VK_NULL_HANDLE) }
    , m_queue{ std::exchange(other.m_queue, VK_NULL_HANDLE) }
    , m_surface{ std::exchange(other.m_surface, VK_NULL_HANDLE) }
    , m_swapchain{ std::exchange(other.m_swapchain, VK_NULL_HANDLE) }
    , m_format{ std::exchange(other.m_format, VK_FORMAT_UNDEFINED) }
    , m_extent{ std::exchange(other.m_extent, {}) }
    , m_images{ std::exchange(other.m_images, {}) }
    , m_renderFinished{ std::exchange(other.m_renderFinished, {}) }
{}

Swapchain& Swapchain::operator=(Swapchain&& other) noexcept
{
    if(this == &other)
        return *this;

    destroy();

    m_device = std::exchange(other.m_device, VK_NULL_HANDLE);
    m_physicalDevice = std::exchange(other.m_physicalDevice, VK_NULL_HANDLE);
    m_queue = std::exchange(other.m_queue, VK_NULL_HANDLE);
    m_surface = std::exchange(other.m_surface, VK_NULL_HANDLE);
    m_swapchain = std::exchange(other.m_swapchain, VK_NULL_HANDLE);
    m_format = std::exchange(other.m_format, VK_FORMAT_UNDEFINED);
    m_extent = std::exchange(other.m_extent, {});
    m_images = std::exchange(other.m_images, {});
    m_renderFinished = std::exchange(other.m_renderFinished, {});

    return *this;
}

void Swapchain::recreate(VkExtent2D framebufferExtent)
{
    create(framebufferExtent);
}

Swapchain::Acquired Swapchain::acquire(VkSemaphore signalWhenReady)
{
    std::uint32_t imageIndex{ 0 };
    const auto result{ vkAcquireNextImageKHR(
        m_device, m_swapchain, std::numeric_limits<std::uint64_t>::max(), signalWhenReady, VK_NULL_HANDLE, &imageIndex
    ) };

    return { .imageIndex = imageIndex, .status = ::toStatus(result, "vkAcquireNextImageKHR failed") };
}

Swapchain::Status Swapchain::present(std::uint32_t imageIndex)
{
    VkPresentInfoKHR presentInfo{};
    presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores = &m_renderFinished.at(imageIndex);
    presentInfo.swapchainCount = 1;
    presentInfo.pSwapchains = &m_swapchain;
    presentInfo.pImageIndices = &imageIndex;

    return ::toStatus(vkQueuePresentKHR(m_queue, &presentInfo), "vkQueuePresentKHR failed");
}

void Swapchain::create(VkExtent2D framebufferExtent)
{
    VkSurfaceCapabilitiesKHR surfaceCapabilities;
    chk(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(m_physicalDevice, m_surface, &surfaceCapabilities));
    if((surfaceCapabilities.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT) == 0u)
        fatal("swapchain does not support TRANSFER_DST usage");

    const auto surfaceFormat{ ::chooseSurfaceFormat(m_physicalDevice, m_surface) };

    VkFormatProperties formatProperties;
    vkGetPhysicalDeviceFormatProperties(m_physicalDevice, surfaceFormat.format, &formatProperties);
    if((formatProperties.optimalTilingFeatures & VK_FORMAT_FEATURE_BLIT_DST_BIT) == 0u)
        fatal("swapchain format cannot be a blit destination");

    const auto extent{ ::chooseExtent(surfaceCapabilities, framebufferExtent) };

    std::uint32_t imageCount{ surfaceCapabilities.minImageCount + 1 };
    if(surfaceCapabilities.maxImageCount > 0)
        imageCount = std::min(imageCount, surfaceCapabilities.maxImageCount);

    VkSwapchainCreateInfoKHR swapchainCI{};
    swapchainCI.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    swapchainCI.surface = m_surface;
    swapchainCI.minImageCount = imageCount;
    swapchainCI.imageFormat = surfaceFormat.format;
    swapchainCI.imageColorSpace = surfaceFormat.colorSpace;
    swapchainCI.imageExtent = extent;
    swapchainCI.imageArrayLayers = 1;
    swapchainCI.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    swapchainCI.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    swapchainCI.preTransform = surfaceCapabilities.currentTransform;
    swapchainCI.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    swapchainCI.presentMode = VK_PRESENT_MODE_FIFO_KHR;
    swapchainCI.clipped = VK_TRUE;
    swapchainCI.oldSwapchain = m_swapchain;

    VkSwapchainKHR newSwapchain{ VK_NULL_HANDLE };
    chk(vkCreateSwapchainKHR(m_device, &swapchainCI, nullptr, &newSwapchain));

    destroy();

    m_swapchain = newSwapchain;
    m_format = surfaceFormat.format;
    m_extent = extent;

    std::uint32_t swapchainImageCount{ 0 };
    vkGetSwapchainImagesKHR(m_device, m_swapchain, &swapchainImageCount, nullptr);
    m_images.resize(swapchainImageCount);
    vkGetSwapchainImagesKHR(m_device, m_swapchain, &swapchainImageCount, m_images.data());

    VkSemaphoreCreateInfo semaphorCI{};
    semaphorCI.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

    m_renderFinished.resize(swapchainImageCount);
    for(auto& semaphore : m_renderFinished)
        chk(vkCreateSemaphore(m_device, &semaphorCI, nullptr, &semaphore));
}

void Swapchain::destroySemaphores()
{
    for(auto& semaphore : m_renderFinished)
        vkDestroySemaphore(m_device, semaphore, nullptr);

    m_renderFinished.clear();
}

void Swapchain::destroy()
{
    destroySemaphores();

    if(m_swapchain != VK_NULL_HANDLE)
        vkDestroySwapchainKHR(m_device, m_swapchain, nullptr);

    m_swapchain = VK_NULL_HANDLE;
}

} // namespace yar

