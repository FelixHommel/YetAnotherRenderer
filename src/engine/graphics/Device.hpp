#pragma once

#include "graphics/Instance.hpp"
#include "graphics/Surface.hpp"

#include <vk_mem_alloc.h>
#include <vulkan/vulkan_core.h>

#include <cstdint>
#include <vector>

namespace yar
{

/// \brief RAII-style wrapper for \ref VkDevice and related functionality.
///
/// Control the physical device, device, queue, and a global command pool.
class Device
{
public:
    struct Requirements
    {
        std::vector<VkFormat> formats;
    };

    Device(const Instance& instance, const Surface& surface, const Requirements& requirements = {});
    ~Device();

    Device(const Device&) = delete;
    Device& operator=(const Device&) = delete;
    Device(Device&& other) noexcept;
    Device& operator=(Device&& other) noexcept;

    [[nodiscard]] VkDevice handle() const noexcept { return m_device; }
    [[nodiscard]] VkPhysicalDevice physicalDevice() const noexcept { return m_physicalDevice; }
    [[nodiscard]] VkQueue queue() const noexcept { return m_queue; }
    [[nodiscard]] std::uint32_t queueFamily() const noexcept { return m_queueFamily; }
    [[nodiscard]] VmaAllocator allocator() const noexcept { return m_allocator; }
    [[nodiscard]] VkCommandPool commandPool() const noexcept { return m_cmdPool; }

    [[nodiscard]] std::uint32_t findMemoryType(std::uint32_t typeBits, VkMemoryPropertyFlags propertyFlags) const;
    [[nodiscard]] VkCommandBuffer beginOneTime() const;
    void endOneTime(VkCommandBuffer cmdBuffer) const;

private:
    VkInstance m_instance{ VK_NULL_HANDLE };

    VkPhysicalDevice m_physicalDevice{ VK_NULL_HANDLE };
    VkDevice m_device{ VK_NULL_HANDLE };

    VkPhysicalDeviceMemoryProperties m_memoryProperties{};

    // NOTE: Extract Queue to separate class once more than one queue are needed
    std::uint32_t m_queueFamily{ 0 };
    VkQueue m_queue{ VK_NULL_HANDLE };

    VmaAllocator m_allocator{ VK_NULL_HANDLE };

    VkCommandPool m_cmdPool{ VK_NULL_HANDLE };

    void pickPhysicalDevice(const Surface& surface, const Requirements& requirements);
    void createDevice();
    void createAllocator();
    void createCommandPool();

    std::vector<VkPhysicalDevice> getAllPhysicalDevices();

    void destroy();
};

} // namespace yar

