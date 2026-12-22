#include "Device.hpp"
#include "FatalFailure.hpp"
#include "VulkanCheck.hpp"
#include "graphics/Instance.hpp"
#include "graphics/Surface.hpp"

#include <algorithm>
#include <spdlog/spdlog.h>
#include <vk_mem_alloc.h>
#include <vulkan/vulkan_core.h>

#include <array>
#include <cstdint>
#include <cstring>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace
{

bool hasSwapchainExtension(const VkPhysicalDevice& physicalDevice)
{
    std::uint32_t extensionCount{ 0 };
    vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &extensionCount, nullptr);
    std::vector<VkExtensionProperties> extensionProperties(extensionCount);
    vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &extensionCount, extensionProperties.data());

    for(const auto& extension : extensionProperties)
    {
        if(std::strcmp(extension.extensionName, VK_KHR_SWAPCHAIN_EXTENSION_NAME) == 0)
            return true;
    }

    return false;
}

std::optional<std::uint32_t> findQueueFamily(const VkPhysicalDevice& physicalDevice, const yar::Surface& surface)
{
    std::uint32_t queueFamilyCount{ 0 };
    vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyCount, nullptr);
    std::vector<VkQueueFamilyProperties> queueFamilyProperties(queueFamilyCount);
    vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyCount, queueFamilyProperties.data());

    for(std::uint32_t index{ 0 }; const auto& properties : queueFamilyProperties)
    {
        VkBool32 present{ VK_FALSE };
        vkGetPhysicalDeviceSurfaceSupportKHR(physicalDevice, index, surface.handle(), &present);

        if(((properties.queueFlags & VK_QUEUE_GRAPHICS_BIT) != VK_FALSE) && present == VK_TRUE)
            return std::make_optional(index);

        ++index;
    }

    return std::nullopt;
}

int scorePhysicalDevice(const VkPhysicalDevice& physicalDevice)
{
    VkPhysicalDeviceProperties physicalDeviceProperties;
    vkGetPhysicalDeviceProperties(physicalDevice, &physicalDeviceProperties);

    return (physicalDeviceProperties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) ? 1 : 0;
}

} // namespace

namespace yar
{

Device::Device(const Instance& instance, const Surface& surface, const Requirements& requirements)
    : m_instance{ instance.handle() }
{
    pickPhysicalDevice(surface, requirements);
    createDevice();
    createAllocator();
    createCommandPool();

    spdlog::trace("Successfully created a device");
}

Device::~Device()
{
    destroy();
}

Device::Device(Device&& other) noexcept
    : m_instance{ std::exchange(other.m_instance, VK_NULL_HANDLE) }
    , m_physicalDevice{ std::exchange(other.m_physicalDevice, VK_NULL_HANDLE) }
    , m_device{ std::exchange(other.m_device, VK_NULL_HANDLE) }
    , m_memoryProperties{ std::exchange(other.m_memoryProperties, {}) }
    , m_queueFamily{ std::exchange(other.m_queueFamily, 0) }
    , m_queue{ std::exchange(other.m_queue, VK_NULL_HANDLE) }
    , m_allocator{ std::exchange(other.m_allocator, VK_NULL_HANDLE) }
    , m_cmdPool{ std::exchange(other.m_cmdPool, VK_NULL_HANDLE) }
{}
Device& Device::operator=(Device&& other) noexcept
{
    if(this == &other)
        return *this;

    destroy();

    m_instance = std::exchange(other.m_instance, VK_NULL_HANDLE);
    m_physicalDevice = std::exchange(other.m_physicalDevice, VK_NULL_HANDLE);
    m_device = std::exchange(other.m_device, VK_NULL_HANDLE);
    m_memoryProperties = std::exchange(other.m_memoryProperties, {});
    m_queueFamily = std::exchange(other.m_queueFamily, 0);
    m_queue = std::exchange(other.m_queue, VK_NULL_HANDLE);
    m_allocator = std::exchange(other.m_allocator, VK_NULL_HANDLE);
    m_cmdPool = std::exchange(other.m_cmdPool, VK_NULL_HANDLE);

    return *this;
}

std::uint32_t Device::findMemoryType(std::uint32_t typeBits, VkMemoryPropertyFlags propertyFlags) const
{
    const std::span<const VkMemoryType> memoryTypes{ m_memoryProperties.memoryTypes,
                                                     m_memoryProperties.memoryTypeCount };

    for(std::uint32_t bitshiftOffset{ 0 }; const auto& type : memoryTypes)
    {
        if(((typeBits & (1u << bitshiftOffset)) != 0u) && (type.propertyFlags & propertyFlags) == propertyFlags)
            return bitshiftOffset;

        ++bitshiftOffset;
    }

    fatal("no suitable memory type found");
}

VkCommandBuffer Device::beginOneTime() const
{
    VkCommandBufferAllocateInfo cmdBufferAI{};
    cmdBufferAI.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    cmdBufferAI.commandPool = m_cmdPool;
    cmdBufferAI.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cmdBufferAI.commandBufferCount = 1;

    VkCommandBuffer cmdBuffer{ VK_NULL_HANDLE };
    chk(vkAllocateCommandBuffers(m_device, &cmdBufferAI, &cmdBuffer));

    VkCommandBufferBeginInfo cmdBI{};
    cmdBI.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    cmdBI.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    chk(vkBeginCommandBuffer(cmdBuffer, &cmdBI));

    return cmdBuffer;
}

void Device::endOneTime(VkCommandBuffer cmdBuffer) const
{
    chk(vkEndCommandBuffer(cmdBuffer));

    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &cmdBuffer;
    chk(vkQueueSubmit(m_queue, 1, &submitInfo, VK_NULL_HANDLE));
    chk(vkQueueWaitIdle(m_queue));

    vkFreeCommandBuffers(m_device, m_cmdPool, 1, &cmdBuffer);
}

void Device::pickPhysicalDevice(const Surface& surface, const Requirements& requirements)
{
    const auto allPhysicalDevices{ getAllPhysicalDevices() };

    for(int highScore{ -1 }; const auto& physicalDevice : allPhysicalDevices)
    {
        VkPhysicalDeviceProperties physicalDeviceProperties{};
        vkGetPhysicalDeviceProperties(physicalDevice, &physicalDeviceProperties);
        if(physicalDeviceProperties.apiVersion < Instance::apiVersion())
            continue;

        if(!hasSwapchainExtension(physicalDevice))
            continue;

        VkPhysicalDeviceFeatures features;
        vkGetPhysicalDeviceFeatures(physicalDevice, &features);
        if(features.shaderStorageImageExtendedFormats == VK_FALSE)
            continue;

        const bool hasFormatRequirements{ std::ranges::all_of(
            requirements.formats, [&physicalDevice](const VkFormat& format) {
                VkFormatProperties formatProperties{};
                vkGetPhysicalDeviceFormatProperties(physicalDevice, format, &formatProperties);

                return (formatProperties.optimalTilingFeatures & VK_FORMAT_FEATURE_STORAGE_IMAGE_BIT) != 0;
            }
        ) };
        if(!hasFormatRequirements)
            continue;

        const auto queueFamily{ findQueueFamily(physicalDevice, surface) };
        if(!queueFamily.has_value())
            continue;

        if(const auto score{ scorePhysicalDevice(physicalDevice) }; score > highScore)
        {
            highScore = score;
            m_physicalDevice = physicalDevice;
            m_queueFamily = *queueFamily;
        }
    }

    if(m_physicalDevice == VK_NULL_HANDLE)
        fatal("no suitable GPU (needs swapchain, graphics+present queue, and shaderStorageImageExtendedFormats)");

    VkPhysicalDeviceProperties properties;
    vkGetPhysicalDeviceProperties(m_physicalDevice, &properties);
    spdlog::info("Selected GPU: {}", properties.deviceName);

    vkGetPhysicalDeviceMemoryProperties(m_physicalDevice, &m_memoryProperties);
}

void Device::createDevice()
{
    constexpr float PRIORITY{ 1.f };
    VkDeviceQueueCreateInfo deviceQueueCI{};
    deviceQueueCI.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    deviceQueueCI.queueFamilyIndex = m_queueFamily;
    deviceQueueCI.queueCount = 1;
    deviceQueueCI.pQueuePriorities = &PRIORITY;

    VkPhysicalDeviceFeatures physicalDeviceFeatures{};
    physicalDeviceFeatures.shaderStorageImageExtendedFormats = VK_TRUE;

    constexpr std::array<const char*, 1> EXTENSIONS{ VK_KHR_SWAPCHAIN_EXTENSION_NAME };
    VkDeviceCreateInfo deviceCI{};
    deviceCI.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    deviceCI.queueCreateInfoCount = 1;
    deviceCI.pQueueCreateInfos = &deviceQueueCI;
    deviceCI.enabledExtensionCount = static_cast<std::uint32_t>(EXTENSIONS.size());
    deviceCI.pEnabledFeatures = &physicalDeviceFeatures;
    deviceCI.ppEnabledExtensionNames = EXTENSIONS.data();
    chk(vkCreateDevice(m_physicalDevice, &deviceCI, nullptr, &m_device));

    vkGetDeviceQueue(m_device, m_queueFamily, 0, &m_queue);
}

void Device::createAllocator()
{
    VmaVulkanFunctions functions{};
    functions.vkGetInstanceProcAddr = vkGetInstanceProcAddr;
    functions.vkGetDeviceProcAddr = vkGetDeviceProcAddr;

    VmaAllocatorCreateInfo allocatorCI{};
    allocatorCI.instance = m_instance;
    allocatorCI.physicalDevice = m_physicalDevice;
    allocatorCI.device = m_device;
    allocatorCI.pVulkanFunctions = &functions;
    allocatorCI.vulkanApiVersion = Instance::apiVersion();
    chk(vmaCreateAllocator(&allocatorCI, &m_allocator));
}

void Device::createCommandPool()
{
    VkCommandPoolCreateInfo cmdPoolCI{};
    cmdPoolCI.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    cmdPoolCI.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    cmdPoolCI.queueFamilyIndex = m_queueFamily;
    chk(vkCreateCommandPool(m_device, &cmdPoolCI, nullptr, &m_cmdPool));
}

std::vector<VkPhysicalDevice> Device::getAllPhysicalDevices()
{
    std::uint32_t physicalDeviceCount{ 0 };
    vkEnumeratePhysicalDevices(m_instance, &physicalDeviceCount, nullptr);

    if(physicalDeviceCount == 0)
        fatal("no vulkan-capable GPU was found");

    std::vector<VkPhysicalDevice> physicalDevices(physicalDeviceCount);
    vkEnumeratePhysicalDevices(m_instance, &physicalDeviceCount, physicalDevices.data());

    return physicalDevices;
}

void Device::destroy()
{
    if(m_device == VK_NULL_HANDLE)
        return;

    vkDestroyCommandPool(m_device, m_cmdPool, nullptr);
    vmaDestroyAllocator(m_allocator);

    vkDestroyDevice(m_device, nullptr);
}

} // namespace yar

