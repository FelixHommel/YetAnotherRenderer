#include "VulcanCheck.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <print>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

#include <glm/geometric.hpp>
#include <glm/glm.hpp>
#include <glm/trigonometric.hpp>
#include <vulkan/vulkan_core.h>
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <spdlog/spdlog.h>
#include <vulkan/vk_platform.h>

#if !defined(SHADER_DIR)
#    define SHADER_DIR "."
#endif

using namespace yar;

namespace
{

constexpr auto WINDOW_WIDTH{ 1280 };
constexpr auto WINDOW_HEIGHT{ 720 };

constexpr auto COLORS_PER_PALETTE{ 256uz };
constexpr std::uint32_t GRID_DIM{ 128 }; ///< The voxel grid has a dimension of GRID_DIM^3
constexpr std::uint32_t FRAMES_IN_FLIGHT{ 2 };
constexpr VkFormat VOXEL_FORMAT{ VK_FORMAT_R8_UINT };
constexpr VkFormat OUTPUT_FORMAT{ VK_FORMAT_R8G8B8A8_UNORM };

struct Image
{
    VkImage image{ VK_NULL_HANDLE };
    VkDeviceMemory memory{ VK_NULL_HANDLE };
    VkImageView imageView{ VK_NULL_HANDLE };
};

struct Buffer
{
    VkBuffer buffer{ VK_NULL_HANDLE };
    VkDeviceMemory memory{ VK_NULL_HANDLE };
};

struct PushConstants
{
    glm::vec4 camPos;
    glm::vec4 camFwd;
    glm::vec4 camRight;
    glm::vec4 camUp;
    glm::vec4 params; ///< x := tan(fovY / 2); y := aspect ratio
};

[[noreturn]] void fatal(std::string_view msg)
{
    std::println("FATAL: {}", msg);
    std::exit(1);
}

VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT severity,
    [[maybe_unused]] VkDebugUtilsMessageTypeFlagsEXT messageType,
    const VkDebugUtilsMessengerCallbackDataEXT* pData,
    [[maybe_unused]] void* pUserData
)
{
    if(severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT)
        std::println(std::cerr, "[validation] {}", pData->pMessage);

    return VK_FALSE;
}

using ColorPalette = std::array<glm::vec4, COLORS_PER_PALETTE>;

std::vector<std::uint8_t> makeScene()
{
    std::vector<std::uint8_t> voxels(static_cast<std::size_t>(GRID_DIM * GRID_DIM * GRID_DIM));

    const auto at{ [&voxels](std::size_t x, std::size_t y, std::size_t z) -> std::uint8_t& {
        return voxels.at(x + (static_cast<std::size_t>(GRID_DIM) * y) + (static_cast<std::size_t>(GRID_DIM) * z));
    } };

    // NOLINTBEGIN(readability-magic-numbers): For the purpose of generating a color palette magic numbers are fine.
    for(std::size_t z{ 0 }; z < GRID_DIM; ++z)
    {
        for(std::size_t y{ 0 }; y < GRID_DIM; ++y)
        {
            for(std::size_t x{ 0 }; x < GRID_DIM; ++x)
            {
                // Make a checkered ground
                if(y < 8)
                    at(x, y, z) = ((((x / 8) + (z / 8)) & 1) != 0u) ? 1 : 2;

                const float dx{ static_cast<float>(x) - 64.f };
                const float dy{ static_cast<float>(y) - 64.f };
                const float dz{ static_cast<float>(z) - 64.f };

                // Make a sphere
                if((dx * dx) + (dy * dy) + (dz * dz) < (24.f * 24.f))
                    at(x, y, z) = 3;

                // Make a pillar
                if(x > 100 && x < 110 && z > 20 && z < 30 && y < 50)
                    at(x, y, z) = 4;
            }
        }
    }
    // NOLINTEND(readability-magic-numbers)

    return std::move(voxels);
}

void fillPallete(ColorPalette& out)
{
    // NOLINTBEGIN(readability-magic-numbers): For the purpose of generating a color palette magic numbers are fine.
    for(std::size_t i{ 0 }; i < COLORS_PER_PALETTE; ++i)
    {
        out.at(i)[0] = out.at(i)[1] = out.at(i)[2] = 0.5f;
        out.at(i)[3] = 1.f;
    }

    const auto set{ [&out](std::size_t i, float r, float g, float b) {
        out.at(i)[0] = r;
        out.at(i)[1] = g;
        out.at(i)[2] = b;
    } };

    set(1, 0.3f, 0.3f, 0.32f);
    set(2, 0.45f, 0.45f, 0.48f);
    set(3, 0.85f, 0.2f, 0.15f);
    set(4, 0.9f, 0.75f, 0.2f);
    // NOLINTEND(readability-magic-numbers)
}

void imageBarrier(
    VkCommandBuffer cmdBuffer,
    VkImage img,
    VkImageLayout oldLayout,
    VkImageLayout newLayout,
    VkPipelineStageFlags srcStage,
    VkAccessFlags srcAccess,
    VkPipelineStageFlags dstStage,
    VkAccessFlags dstAccess
)
{
    VkImageMemoryBarrier barrier;
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.oldLayout = oldLayout;
    barrier.newLayout = newLayout;
    barrier.srcAccessMask = srcAccess;
    barrier.dstAccessMask = dstAccess;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = img;
    barrier.subresourceRange = {
        .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
        .baseMipLevel = 0,
        .levelCount = 1,
        .baseArrayLayer = 0,
        .layerCount = 1,
    };

    vkCmdPipelineBarrier(cmdBuffer, srcStage, dstStage, 0, 0, nullptr, 0, nullptr, 1, &barrier);
}

std::vector<std::uint32_t> readSpirv(const std::filesystem::path& filepath)
{
    std::ifstream fstream{ filepath, std::ios::binary | std::ios::ate };

    if(!fstream)
    {
        std::println(std::cerr, "Cannot open shader file: {}", filepath.string());
        fatal("Did the shader compile?");
    }

    const std::size_t bytes{ static_cast<std::size_t>(fstream.tellg()) };
    std::vector<std::uint32_t> code((bytes + 3) / 4); // NOLINT(readability-magic-numbers)
    fstream.seekg(0);
    fstream.read(reinterpret_cast<char*>(code.data()), std::streamsize(bytes));

    return code;
}

} // namespace

class App
{
public:
    App()
    {
        initWinow();
        createInstance();
        chk(glfwCreateWindowSurface(m_instance, m_window, nullptr, &m_surface));
        pickPhysicalDevice();
        createDevice();
        createCommandObjects();
        createSwapchain();
        createVoxelResources();
        createOutputImage();
        createPipeline();
        writeDescriptors();
    }

    ~App()
    {
        vkDeviceWaitIdle(m_device);

        for(auto& frame : m_frames)
        {
            vkDestroySemaphore(m_device, frame.imageAvailableSem, nullptr);
            vkDestroyFence(m_device, frame.inFlight, nullptr);
        }

        destroySwapchainResources();

        vkDestroyPipeline(m_device, m_pipeline, nullptr);
        vkDestroyPipelineLayout(m_device, m_pipelineLayout, nullptr);
        vkDestroyDescriptorPool(m_device, m_descriptorPool, nullptr);
        vkDestroyDescriptorSetLayout(m_device, m_setLayout, nullptr);

        vkUnmapMemory(m_device, m_palette.memory);
        destroyBuffer(m_palette);
        destroyImage(m_voxels);

        vkDestroyCommandPool(m_device, m_cmdPool, nullptr);
        vkDestroyDevice(m_device, nullptr);
        vkDestroySurfaceKHR(m_instance, m_surface, nullptr);
        if(m_debugMessenger != VK_NULL_HANDLE)
        {
            const auto destroy{ reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
                vkGetInstanceProcAddr(m_instance, "vkDestroyDebugUtilsMessengerEXT")
            ) };

            if(destroy != nullptr)
                destroy(m_instance, m_debugMessenger, nullptr);
        }
        vkDestroyInstance(m_instance, nullptr);

        glfwDestroyWindow(m_window);
        glfwTerminate();
    }

    App(const App&) = delete;
    App& operator=(const App&) = delete;
    App(App&&) = delete;
    App& operator=(App&&) = delete;

    void run()
    {
        constexpr auto MS_FRAME_MOD{ 1000.0 };

        double lastTime{ glfwGetTime() };
        int frameCount{ 0 };

        while(glfwWindowShouldClose(m_window) != GLFW_TRUE)
        {
            glfwPollEvents();

            if(glfwGetKey(m_window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
                glfwSetWindowShouldClose(m_window, GLFW_TRUE);

            drawFrame(static_cast<float>(glfwGetTime()));

            ++frameCount;
            const double now{ glfwGetTime() };
            if(now - lastTime >= 0.5)
            {
                std::array<char, 128> titleBuffer{}; // NOLINT(readability-magic-numbers)
                std::snprintf(
                    titleBuffer.data(),
                    titleBuffer.size(),
                    "voxel compute - %.1f ms/frame (%d fps)",
                    MS_FRAME_MOD * (now - lastTime) / frameCount,
                    static_cast<int>(frameCount / (now - lastTime))
                );

                glfwSetWindowTitle(m_window, titleBuffer.data());

                lastTime = now;
                frameCount = 0;
            }
        }

        vkDeviceWaitIdle(m_device);
    }

private:
    static constexpr auto DESCRIPTOR_COUNT{ 3uz };

    struct Frame
    {
        VkCommandBuffer cmdBuffer{ VK_NULL_HANDLE };
        VkSemaphore imageAvailableSem{ VK_NULL_HANDLE };
        VkFence inFlight{ VK_NULL_HANDLE };
    };

    GLFWwindow* m_window{ nullptr };
    bool m_framebufferResized{ false };
    VkInstance m_instance{ VK_NULL_HANDLE };
    VkDebugUtilsMessengerEXT m_debugMessenger{ VK_NULL_HANDLE };
    VkSurfaceKHR m_surface{ VK_NULL_HANDLE };
    VkPhysicalDevice m_physicalDevice{ VK_NULL_HANDLE };
    VkPhysicalDeviceMemoryProperties m_memoryProperties{};
    VkDevice m_device{ VK_NULL_HANDLE };
    std::uint32_t m_queueFamily{ 0 };
    VkQueue m_queue{ VK_NULL_HANDLE };

    VkSwapchainKHR m_swapchain{ VK_NULL_HANDLE };
    VkFormat m_swapchainFormat{};
    VkExtent2D m_swapchainExtent{};
    std::vector<VkImage> m_swapchainImages;
    std::vector<VkSemaphore> m_renderFinishedSem;

    VkCommandPool m_cmdPool{ VK_NULL_HANDLE };
    std::array<Frame, ::FRAMES_IN_FLIGHT> m_frames;
    std::uint32_t m_frameIndex{ 0 };

    Image m_voxels;
    Image m_output;
    Buffer m_palette;
    void* m_paletteMapped{ nullptr };

    VkDescriptorSetLayout m_setLayout{ VK_NULL_HANDLE };
    VkPipelineLayout m_pipelineLayout{ VK_NULL_HANDLE };
    VkPipeline m_pipeline{ VK_NULL_HANDLE };
    VkDescriptorPool m_descriptorPool{ VK_NULL_HANDLE };
    VkDescriptorSet m_descriptorSet{ VK_NULL_HANDLE };

    void initWinow()
    {
        if(glfwInit() != GLFW_TRUE)
            fatal("glfwInit failed");

        if(glfwVulkanSupported() != GLFW_TRUE)
            fatal("GLFW: Vulkan not supported");

        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
        m_window = glfwCreateWindow(::WINDOW_WIDTH, ::WINDOW_HEIGHT, "voxel compute", nullptr, nullptr);

        if(m_window == nullptr)
            fatal("failed to create a window with glfw");

        glfwSetWindowUserPointer(m_window, this);
        glfwSetFramebufferSizeCallback(m_window, [](GLFWwindow* window, int, int) {
            static_cast<App*>(glfwGetWindowUserPointer(window))->m_framebufferResized = true;
        });
    }
    void createInstance()
    {
        std::uint32_t glfwExtensionsCoun{ 0 };
        const auto* glfwExtensions{ glfwGetRequiredInstanceExtensions(&glfwExtensionsCoun) };

        std::vector<const char*> extensions(glfwExtensions, std::next(glfwExtensions, glfwExtensionsCoun));
        std::vector<const char*> layers;

        bool validation{ false };

#if !defined(NDEBUG)
        std::uint32_t layerPropertiesCount{ 0 };
        vkEnumerateInstanceLayerProperties(&layerPropertiesCount, nullptr);
        std::vector<VkLayerProperties> layerProperties(layerPropertiesCount);
        vkEnumerateInstanceLayerProperties(&layerPropertiesCount, layerProperties.data());

        for(auto& layerProp : layerProperties)
        {
            if(std::strcmp(layerProp.layerName, "VK_LAYER_KHRONOS_validation") == 0)
                validation = true;
        }

        if(!validation)
            std::println(std::cerr, "Validation layers not found despite being requested");
#endif

        if(validation)
        {
            layers.push_back("VK_LAYER_KHRONOS_validation");
            extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
        }

        VkApplicationInfo appInfo{};
        appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
        appInfo.pApplicationName = "voxel compute";
        appInfo.applicationVersion = VK_MAKE_VERSION(0, 0, 1);
        appInfo.pEngineName = "no engine";
        appInfo.engineVersion = VK_MAKE_VERSION(0, 0, 1);
        appInfo.apiVersion = VK_API_VERSION_1_4;

        VkInstanceCreateInfo instanceCI{};
        instanceCI.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        instanceCI.pApplicationInfo = &appInfo;
        instanceCI.enabledExtensionCount = static_cast<std::uint32_t>(extensions.size());
        instanceCI.ppEnabledExtensionNames = extensions.data();
        instanceCI.enabledLayerCount = static_cast<std::uint32_t>(layers.size());
        instanceCI.ppEnabledLayerNames = layers.data();

        chk(vkCreateInstance(&instanceCI, nullptr, &m_instance));

        if(validation)
        {
            const auto create{ reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
                vkGetInstanceProcAddr(m_instance, "vkCreateDebugUtilsMessengerEXT")
            ) };

            VkDebugUtilsMessengerCreateInfoEXT debugMessengerCI{};
            debugMessengerCI.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
            debugMessengerCI.messageSeverity
                = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
            debugMessengerCI.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT
                                         | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT
                                         | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
            debugMessengerCI.pfnUserCallback = ::debugCallback;

            if(create != nullptr)
                create(m_instance, &debugMessengerCI, nullptr, &m_debugMessenger);
        }
    }
    void pickPhysicalDevice()
    {
        std::uint32_t physicalDeviceCount{ 0 };
        vkEnumeratePhysicalDevices(m_instance, &physicalDeviceCount, nullptr);

        if(physicalDeviceCount == 0)
            fatal("no vulkan-capable GPU was found");

        std::vector<VkPhysicalDevice> physicalDevices(physicalDeviceCount);
        vkEnumeratePhysicalDevices(m_instance, &physicalDeviceCount, physicalDevices.data());

        int highScore{ -1 };
        for(const auto& dev : physicalDevices)
        {
            std::uint32_t extensionCount{ 0 };
            vkEnumerateDeviceExtensionProperties(dev, nullptr, &extensionCount, nullptr);
            std::vector<VkExtensionProperties> extensionProperties(extensionCount);
            vkEnumerateDeviceExtensionProperties(dev, nullptr, &extensionCount, extensionProperties.data());

            bool hasSwapchain{ false };
            for(auto& extension : extensionProperties)
                if(std::strcmp(extension.extensionName, VK_KHR_SWAPCHAIN_EXTENSION_NAME) == 0)
                    hasSwapchain = true;

            if(!hasSwapchain)
                continue;

            VkPhysicalDeviceFeatures features;
            vkGetPhysicalDeviceFeatures(dev, &features);
            if(features.shaderStorageImageExtendedFormats == VK_FALSE)
                continue;

            VkFormatProperties formatProperties;
            vkGetPhysicalDeviceFormatProperties(dev, ::VOXEL_FORMAT, &formatProperties);
            if((formatProperties.optimalTilingFeatures & VK_FORMAT_FEATURE_STORAGE_IMAGE_BIT) == VK_FALSE)
                continue;

            std::uint32_t queueFamilyCount{ 0 };
            vkGetPhysicalDeviceQueueFamilyProperties(dev, &queueFamilyCount, nullptr);
            std::vector<VkQueueFamilyProperties> queueFamilyProperties(queueFamilyCount);
            vkGetPhysicalDeviceQueueFamilyProperties(dev, &queueFamilyCount, queueFamilyProperties.data());

            int family{ -1 };
            for(std::uint32_t i{ 0 }; i < queueFamilyCount; ++i)
            {
                VkBool32 present{ VK_FALSE };
                vkGetPhysicalDeviceSurfaceSupportKHR(dev, i, m_surface, &present);

                if(((queueFamilyProperties.at(i).queueFlags & VK_QUEUE_GRAPHICS_BIT) != VK_FALSE) && present == VK_TRUE)
                {
                    family = static_cast<int>(i);
                    break;
                }
            }

            if(family < 0)
                continue;

            VkPhysicalDeviceProperties physicalDeviceProperties;
            vkGetPhysicalDeviceProperties(dev, &physicalDeviceProperties);

            const int score{ (physicalDeviceProperties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) ? 1 : 0 };
            if(score > highScore)
            {
                highScore = score;
                m_physicalDevice = dev;
                m_queueFamily = static_cast<std::uint32_t>(family);
            }

            if(m_physicalDevice == VK_NULL_HANDLE)
            {
                fatal(
                    "no suitable GPU (needs swapchain, graphics+present queue, and shaderStorageImageExtendedFormats)"
                );
            }

            VkPhysicalDeviceProperties properties;
            vkGetPhysicalDeviceProperties(m_physicalDevice, &properties);
            spdlog::info("GPU: {}", properties.deviceName);

            vkGetPhysicalDeviceMemoryProperties(m_physicalDevice, &m_memoryProperties);
        }
    }
    void createDevice()
    {
        const float priority{ 1.f };
        VkDeviceQueueCreateInfo deviceQueueCI{};
        deviceQueueCI.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        deviceQueueCI.queueFamilyIndex = m_queueFamily;
        deviceQueueCI.queueCount = 1;
        deviceQueueCI.pQueuePriorities = &priority;

        VkPhysicalDeviceFeatures physicalDeviceFeatures{};
        physicalDeviceFeatures.shaderStorageImageExtendedFormats = VK_TRUE;

        constexpr std::array<const char*, 1> extensions{ VK_KHR_SWAPCHAIN_EXTENSION_NAME };
        VkDeviceCreateInfo deviceCI{};
        deviceCI.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        deviceCI.queueCreateInfoCount = 1;
        deviceCI.pQueueCreateInfos = &deviceQueueCI;
        deviceCI.pEnabledFeatures = &physicalDeviceFeatures;
        deviceCI.enabledExtensionCount = static_cast<std::uint32_t>(extensions.size());
        deviceCI.ppEnabledExtensionNames = extensions.data();

        chk(vkCreateDevice(m_physicalDevice, &deviceCI, nullptr, &m_device));
        vkGetDeviceQueue(m_device, m_queueFamily, 0, &m_queue);
    }
    void createCommandObjects()
    {
        VkCommandPoolCreateInfo cmdPoolCI{};
        cmdPoolCI.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        cmdPoolCI.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        cmdPoolCI.queueFamilyIndex = m_queueFamily;

        chk(vkCreateCommandPool(m_device, &cmdPoolCI, nullptr, &m_cmdPool));

        std::array<VkCommandBuffer, ::FRAMES_IN_FLIGHT> cmdBuffers{};
        VkCommandBufferAllocateInfo cmdBufferAI{};
        cmdBufferAI.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        cmdBufferAI.commandPool = m_cmdPool;
        cmdBufferAI.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        cmdBufferAI.commandBufferCount = ::FRAMES_IN_FLIGHT;

        chk(vkAllocateCommandBuffers(m_device, &cmdBufferAI, cmdBuffers.data()));

        VkSemaphoreCreateInfo semaphoreCI;
        semaphoreCI.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

        VkFenceCreateInfo fenceCI{};
        fenceCI.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        fenceCI.flags = VK_FENCE_CREATE_SIGNALED_BIT;
        for(std::uint32_t i{ 0 }; i < ::FRAMES_IN_FLIGHT; ++i)
        {
            m_frames.at(i).cmdBuffer = cmdBuffers.at(i);
            chk(vkCreateSemaphore(m_device, &semaphoreCI, nullptr, &m_frames.at(i).imageAvailableSem));
            chk(vkCreateFence(m_device, &fenceCI, nullptr, &m_frames.at(i).inFlight));
        }
    }
    void createSwapchain()
    {
        VkSurfaceCapabilitiesKHR surfaceCapabilities;
        chk(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(m_physicalDevice, m_surface, &surfaceCapabilities));
        if((surfaceCapabilities.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT) == 0u)
            fatal("swapchain does not support TRANSFER_DST usage");

        std::uint32_t surfaceFormatCount{ 0 };
        vkGetPhysicalDeviceSurfaceFormatsKHR(m_physicalDevice, m_surface, &surfaceFormatCount, nullptr);
        std::vector<VkSurfaceFormatKHR> surfaceFormats(surfaceFormatCount);
        vkGetPhysicalDeviceSurfaceFormatsKHR(m_physicalDevice, m_surface, &surfaceFormatCount, surfaceFormats.data());

        VkSurfaceFormatKHR chosenFormat{ surfaceFormats.front() };
        for(const auto& format : surfaceFormats)
        {
            if((format.format == VK_FORMAT_B8G8R8A8_SRGB || format.format == VK_FORMAT_R8G8B8A8_SRGB)
               && format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
            {
                chosenFormat = format;
                break;
            }
        }
        m_swapchainFormat = chosenFormat.format;

        VkFormatProperties formatProperties;
        vkGetPhysicalDeviceFormatProperties(m_physicalDevice, m_swapchainFormat, &formatProperties);
        if((formatProperties.optimalTilingFeatures & VK_FORMAT_FEATURE_BLIT_DST_BIT) == 0u)
            fatal("swapchain format cannot be a blit destination");

        if(surfaceCapabilities.currentExtent.width != std::numeric_limits<std::uint32_t>::max())
            m_swapchainExtent = surfaceCapabilities.currentExtent;
        else
        {
            int width{};
            int height{};
            glfwGetFramebufferSize(m_window, &width, &height);

            m_swapchainExtent.width = std::clamp(
                static_cast<std::uint32_t>(width),
                surfaceCapabilities.minImageExtent.width,
                surfaceCapabilities.maxImageExtent.width
            );
            m_swapchainExtent.height = std::clamp(
                static_cast<std::uint32_t>(height),
                surfaceCapabilities.minImageExtent.height,
                surfaceCapabilities.maxImageExtent.height
            );
        }

        std::uint32_t imageCount{ surfaceCapabilities.minImageCount + 1 };
        if(surfaceCapabilities.maxImageCount > 0)
            imageCount = std::min(imageCount, surfaceCapabilities.maxImageCount);

        VkSwapchainCreateInfoKHR swapchainCI{};
        swapchainCI.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
        swapchainCI.surface = m_surface;
        swapchainCI.minImageCount = imageCount;
        swapchainCI.imageFormat = m_swapchainFormat;
        swapchainCI.imageColorSpace = chosenFormat.colorSpace;
        swapchainCI.imageExtent = m_swapchainExtent;
        swapchainCI.imageArrayLayers = 1;
        swapchainCI.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        swapchainCI.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
        swapchainCI.preTransform = surfaceCapabilities.currentTransform;
        swapchainCI.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
        swapchainCI.presentMode = VK_PRESENT_MODE_FIFO_KHR;
        swapchainCI.clipped = VK_TRUE;
        chk(vkCreateSwapchainKHR(m_device, &swapchainCI, nullptr, &m_swapchain));

        std::uint32_t swapchainImageCount{ 0 };
        vkGetSwapchainImagesKHR(m_device, m_swapchain, &swapchainImageCount, nullptr);
        m_swapchainImages.resize(swapchainImageCount);
        vkGetSwapchainImagesKHR(m_device, m_swapchain, &swapchainImageCount, m_swapchainImages.data());

        m_renderFinishedSem.resize(swapchainImageCount);
        VkSemaphoreCreateInfo semaphorCI{};
        semaphorCI.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
        for(auto& sem : m_renderFinishedSem)
            chk(vkCreateSemaphore(m_device, &semaphorCI, nullptr, &sem));
    }
    void createVoxelResources()
    {
        std::vector<std::uint8_t> scene{ ::makeScene() };
        Buffer staging{ createBuffer(
            scene.size(),
            VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
        ) };

        void* pStagingMemory{ nullptr };
        chk(vkMapMemory(m_device, staging.memory, 0, VK_WHOLE_SIZE, 0, &pStagingMemory));
        std::memcpy(pStagingMemory, scene.data(), scene.size());
        vkUnmapMemory(m_device, staging.memory);

        m_voxels = createImage(
            VK_IMAGE_TYPE_3D,
            ::VOXEL_FORMAT,
            { .width = ::GRID_DIM, .height = ::GRID_DIM, .depth = ::GRID_DIM },
            VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT
        );

        VkCommandBuffer cmdBuffer{ beginOneTime() };

        imageBarrier(
            cmdBuffer,
            m_voxels.image,
            VK_IMAGE_LAYOUT_UNDEFINED,
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
            0,
            VK_PIPELINE_STAGE_TRANSFER_BIT,
            VK_ACCESS_TRANSFER_WRITE_BIT
        );

        VkBufferImageCopy region{};
        region.imageSubresource = {
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .mipLevel = 0,
            .baseArrayLayer = 0,
            .layerCount = 1,
        };
        region.imageExtent = { .width = ::GRID_DIM, .height = ::GRID_DIM, .depth = ::GRID_DIM };
        vkCmdCopyBufferToImage(
            cmdBuffer, staging.buffer, m_voxels.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region
        );

        imageBarrier(
            cmdBuffer,
            m_voxels.image,
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            VK_IMAGE_LAYOUT_GENERAL,
            VK_PIPELINE_STAGE_TRANSFER_BIT,
            VK_ACCESS_TRANSFER_WRITE_BIT,
            VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
            VK_ACCESS_SHADER_READ_BIT
        );

        endOneTime(cmdBuffer);
        destroyBuffer(staging);

        m_palette = createBuffer(
            ::COLORS_PER_PALETTE * glm::vec4::length() * sizeof(glm::vec4::value_type),
            VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
        );

        chk(vkMapMemory(m_device, m_palette.memory, 0, VK_WHOLE_SIZE, 0, &m_paletteMapped));
        fillPallete(*static_cast<ColorPalette*>(m_paletteMapped));
    }

    void createOutputImage()
    {
        m_output = createImage(
            VK_IMAGE_TYPE_2D,
            ::OUTPUT_FORMAT,
            { .width = m_swapchainExtent.width, .height = m_swapchainExtent.height, .depth = 1 },
            VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT
        );

        VkCommandBuffer cmdBuffer{ beginOneTime() };
        imageBarrier(
            cmdBuffer,
            m_output.image,
            VK_IMAGE_LAYOUT_UNDEFINED,
            VK_IMAGE_LAYOUT_GENERAL,
            VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
            0,
            VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
            VK_ACCESS_SHADER_WRITE_BIT
        );

        endOneTime(cmdBuffer);
    }
    void createPipeline()
    {
        constexpr std::array<VkDescriptorSetLayoutBinding, DESCRIPTOR_COUNT> descriptorSetLayoutBindings{
            { {
                  .binding = 0,
                  .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
                  .descriptorCount = 1,
                  .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT,
                  .pImmutableSamplers = nullptr,
              }, {
                  .binding = 1,
                  .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
                  .descriptorCount = 1,
                  .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT,
                  .pImmutableSamplers = nullptr,
              }, {
                  .binding = 2,
                  .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                  .descriptorCount = 1,
                  .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT,
                  .pImmutableSamplers = nullptr,
              } }
        };

        VkDescriptorSetLayoutCreateInfo descriptorSetLayoutCI{};
        descriptorSetLayoutCI.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        descriptorSetLayoutCI.bindingCount = static_cast<std::uint32_t>(descriptorSetLayoutBindings.size());
        descriptorSetLayoutCI.pBindings = descriptorSetLayoutBindings.data();
        chk(vkCreateDescriptorSetLayout(m_device, &descriptorSetLayoutCI, nullptr, &m_setLayout));

        VkPushConstantRange pushConstantRange{
            .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT,
            .offset = 0,
            .size = sizeof(PushConstants),
        };

        VkPipelineLayoutCreateInfo pipelineLayoutCI{};
        pipelineLayoutCI.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        pipelineLayoutCI.setLayoutCount = 1;
        pipelineLayoutCI.pSetLayouts = &m_setLayout;
        pipelineLayoutCI.pushConstantRangeCount = 1;
        pipelineLayoutCI.pPushConstantRanges = &pushConstantRange;
        chk(vkCreatePipelineLayout(m_device, &pipelineLayoutCI, nullptr, &m_pipelineLayout));

        const auto spirv{ ::readSpirv(std::filesystem::path(SHADER_DIR) / "voxel.comp.spv") };
        VkShaderModuleCreateInfo shaderModuleCI{};
        shaderModuleCI.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        shaderModuleCI.codeSize = spirv.size() * sizeof(std::uint32_t);
        shaderModuleCI.pCode = spirv.data();

        VkShaderModule shaderModule{ VK_NULL_HANDLE };
        chk(vkCreateShaderModule(m_device, &shaderModuleCI, nullptr, &shaderModule));

        VkPipelineShaderStageCreateInfo computeStageCI{};
        computeStageCI.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        computeStageCI.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        computeStageCI.module = shaderModule;
        computeStageCI.pName = "main";

        VkComputePipelineCreateInfo computePipelineCI{};
        computePipelineCI.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
        computePipelineCI.stage = computeStageCI;
        computePipelineCI.layout = m_pipelineLayout;
        chk(vkCreateComputePipelines(m_device, VK_NULL_HANDLE, 1, &computePipelineCI, nullptr, &m_pipeline));
        vkDestroyShaderModule(m_device, shaderModule, nullptr);

        constexpr std::array<VkDescriptorPoolSize, 2> descriptorPoolSizes{
            { { .type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, .descriptorCount = 2 },
             { .type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, .descriptorCount = 1 } }
        };

        VkDescriptorPoolCreateInfo descriptorPoolCI{};
        descriptorPoolCI.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
        descriptorPoolCI.maxSets = 1;
        descriptorPoolCI.poolSizeCount = static_cast<std::uint32_t>(descriptorPoolSizes.size());
        descriptorPoolCI.pPoolSizes = descriptorPoolSizes.data();
        chk(vkCreateDescriptorPool(m_device, &descriptorPoolCI, nullptr, &m_descriptorPool));

        VkDescriptorSetAllocateInfo descriptorSetAI{};
        descriptorSetAI.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
        descriptorSetAI.descriptorPool = m_descriptorPool;
        descriptorSetAI.descriptorSetCount = 1;
        descriptorSetAI.pSetLayouts = &m_setLayout;
        chk(vkAllocateDescriptorSets(m_device, &descriptorSetAI, &m_descriptorSet));
    }
    void writeDescriptors()
    {
        VkDescriptorImageInfo outputInfo{
            .sampler = VK_NULL_HANDLE,
            .imageView = m_output.imageView,
            .imageLayout = VK_IMAGE_LAYOUT_GENERAL,
        };
        VkDescriptorImageInfo voxelInfo{
            .sampler = VK_NULL_HANDLE,
            .imageView = m_voxels.imageView,
            .imageLayout = VK_IMAGE_LAYOUT_GENERAL,
        };
        VkDescriptorBufferInfo paletteInfo{
            .buffer = m_palette.buffer,
            .offset = 0,
            .range = ::COLORS_PER_PALETTE * glm::vec4::length() * sizeof(glm::vec4::value_type),
        };

        std::array<VkWriteDescriptorSet, DESCRIPTOR_COUNT> writeDescriptorSets{};
        for(std::size_t i{ 0 }; i < DESCRIPTOR_COUNT; ++i)
        {
            writeDescriptorSets.at(i).sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
            writeDescriptorSets.at(i).dstSet = m_descriptorSet;
            writeDescriptorSets.at(i).dstBinding = static_cast<std::uint32_t>(i);
            writeDescriptorSets.at(i).descriptorCount = 1;
        }

        writeDescriptorSets.at(0).descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
        writeDescriptorSets.at(0).pImageInfo = &outputInfo;
        writeDescriptorSets.at(1).descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
        writeDescriptorSets.at(1).pImageInfo = &voxelInfo;
        writeDescriptorSets.at(2).descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        writeDescriptorSets.at(2).pBufferInfo = &paletteInfo;

        vkUpdateDescriptorSets(
            m_device, static_cast<std::uint32_t>(writeDescriptorSets.size()), writeDescriptorSets.data(), 0, nullptr
        );
    }

    Buffer createBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties)
    {
        Buffer b;

        VkBufferCreateInfo bufferCI{};
        bufferCI.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bufferCI.size = size;
        bufferCI.usage = usage;
        bufferCI.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        chk(vkCreateBuffer(m_device, &bufferCI, nullptr, &b.buffer));

        VkMemoryRequirements memRequirements;
        vkGetBufferMemoryRequirements(m_device, b.buffer, &memRequirements);

        VkMemoryAllocateInfo memoryAI{};
        memoryAI.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        memoryAI.allocationSize = memRequirements.size;
        memoryAI.memoryTypeIndex = findMemoryType(memRequirements.memoryTypeBits, properties);
        chk(vkAllocateMemory(m_device, &memoryAI, nullptr, &b.memory));
        chk(vkBindBufferMemory(m_device, b.buffer, b.memory, 0));

        return std::move(b);
    }

    Image createImage(VkImageType type, VkFormat format, VkExtent3D extent, VkImageUsageFlags usage)
    {
        Image image;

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
        chk(vkCreateImage(m_device, &imageCI, nullptr, &image.image));

        VkMemoryRequirements memRequirements;
        vkGetImageMemoryRequirements(m_device, image.image, &memRequirements);

        VkMemoryAllocateInfo memAI{};
        memAI.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        memAI.allocationSize = memRequirements.size;
        memAI.memoryTypeIndex = findMemoryType(memRequirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        chk(vkAllocateMemory(m_device, &memAI, nullptr, &image.memory));
        chk(vkBindImageMemory(m_device, image.image, image.memory, 0));

        VkImageViewCreateInfo imageViewCI{};
        imageViewCI.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        imageViewCI.image = image.image;
        imageViewCI.viewType = (type == VK_IMAGE_TYPE_3D) ? VK_IMAGE_VIEW_TYPE_3D : VK_IMAGE_VIEW_TYPE_2D;
        imageViewCI.format = format;
        imageViewCI.subresourceRange = {
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .baseMipLevel = 0,
            .levelCount = 1,
            .baseArrayLayer = 0,
            .layerCount = 1,
        };
        chk(vkCreateImageView(m_device, &imageViewCI, nullptr, &image.imageView));

        return image;
    }

    void destroySwapchainResources()
    {
        destroyImage(m_output);

        for(auto& sem : m_renderFinishedSem)
            vkDestroySemaphore(m_device, sem, nullptr);
        m_renderFinishedSem.clear();

        vkDestroySwapchainKHR(m_device, m_swapchain, nullptr);
        m_swapchain = VK_NULL_HANDLE;
    }
    void destroyBuffer(Buffer& buffer)
    {
        vkDestroyBuffer(m_device, buffer.buffer, nullptr);
        vkFreeMemory(m_device, buffer.memory, nullptr);

        buffer = {};
    }
    void destroyImage(Image& image)
    {
        vkDestroyImageView(m_device, image.imageView, nullptr);
        vkDestroyImage(m_device, image.image, nullptr);
        vkFreeMemory(m_device, image.memory, nullptr);

        image = {};
    }

    VkCommandBuffer beginOneTime()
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

    void endOneTime(VkCommandBuffer cmdBuffer)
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

    std::uint32_t findMemoryType(std::uint32_t typeBits, VkMemoryPropertyFlags propertyFlags)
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

    void recreateSwapchain()
    {
        int width{};
        int height{};
        glfwGetFramebufferSize(m_window, &width, &height);

        while(width == 0 || height == 0)
        {
            glfwWaitEvents();
            glfwGetFramebufferSize(m_window, &width, &height);
        }

        vkDeviceWaitIdle(m_device);
        destroySwapchainResources();
        createSwapchain();
        createOutputImage();
        writeDescriptors();
    }

    void recordCommands(VkCommandBuffer cmdBuffer, VkImage swapchainImage, float deltaTime)
    {
        constexpr auto center{ glm::vec3(64.f, 30.f, 64.f) };
        const glm::vec3 pos{
            center + glm::vec3(std::cos(deltaTime * 0.4f) * 150.f, 60.f, std::sin(deltaTime * 0.4f) * 150.f)
        };
        const glm::vec3 fwd{ glm::normalize(center - pos) };
        const glm::vec3 right{ glm::normalize(glm::cross(fwd, glm::vec3(0.f, 1.f, 0.f))) };
        const glm::vec3 up{ glm::cross(right, fwd) };

        const PushConstants pushConstants{
            .camPos = glm::vec4(pos, 0.f),
            .camFwd = glm::vec4(fwd, 0.f),
            .camRight = glm::vec4(right, 0.f),
            .camUp = glm::vec4(up, 0.f),
            .params = glm::vec4(
                std::tan(glm::radians(60.f) * 0.5f),
                (static_cast<float>(m_swapchainExtent.width) / static_cast<float>(m_swapchainExtent.height)),
                0.f,
                0.f
            ),
        };

        vkCmdBindPipeline(cmdBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_pipeline);
        vkCmdBindDescriptorSets(
            cmdBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_pipelineLayout, 0, 1, &m_descriptorSet, 0, nullptr
        );
        vkCmdPushConstants(
            cmdBuffer, m_pipelineLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(pushConstants), &pushConstants
        );
        // NOLINTNEXTLINE(readability-magic-numbers)
        vkCmdDispatch(cmdBuffer, (m_swapchainExtent.width + 7) / 8, (m_swapchainExtent.height + 7) / 8, 1);

        imageBarrier(
            cmdBuffer,
            m_output.image,
            VK_IMAGE_LAYOUT_GENERAL,
            VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
            VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
            VK_ACCESS_SHADER_WRITE_BIT,
            VK_PIPELINE_STAGE_TRANSFER_BIT,
            VK_ACCESS_TRANSFER_READ_BIT
        );

        imageBarrier(
            cmdBuffer,
            swapchainImage,
            VK_IMAGE_LAYOUT_UNDEFINED,
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            VK_PIPELINE_STAGE_TRANSFER_BIT,
            0,
            VK_PIPELINE_STAGE_TRANSFER_BIT,
            VK_ACCESS_TRANSFER_WRITE_BIT
        );

        VkImageBlit blit{};
        blit.srcSubresource = {
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .mipLevel = 0,
            .baseArrayLayer = 0,
            .layerCount = 1,
        };
        blit.dstSubresource = {
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .mipLevel = 0,
            .baseArrayLayer = 0,
            .layerCount = 1,
        };
        blit.srcOffsets[1] = {
            .x = static_cast<std::int32_t>(m_swapchainExtent.width),
            .y = static_cast<std::int32_t>(m_swapchainExtent.height),
            .z = 1,
        };
        blit.dstOffsets[1] = {
            .x = static_cast<std::int32_t>(m_swapchainExtent.width),
            .y = static_cast<std::int32_t>(m_swapchainExtent.height),
            .z = 1,
        };

        vkCmdBlitImage(
            cmdBuffer,
            m_output.image,
            VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
            swapchainImage,
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            1,
            &blit,
            VK_FILTER_NEAREST
        );

        imageBarrier(
            cmdBuffer,
            swapchainImage,
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
            VK_PIPELINE_STAGE_TRANSFER_BIT,
            VK_ACCESS_TRANSFER_WRITE_BIT,
            VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
            0
        );
        imageBarrier(
            cmdBuffer,
            m_output.image,
            VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
            VK_IMAGE_LAYOUT_GENERAL,
            VK_PIPELINE_STAGE_TRANSFER_BIT,
            0,
            VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
            VK_ACCESS_SHADER_WRITE_BIT
        );
    }

    void drawFrame(float deltaTime)
    {
        auto& frame{ m_frames.at(m_frameIndex) };
        chk(vkWaitForFences(m_device, 1, &frame.inFlight, VK_TRUE, std::numeric_limits<std::uint64_t>::max()));

        std::uint32_t imageIndex{ 0 };
        auto result{ vkAcquireNextImageKHR(
            m_device,
            m_swapchain,
            std::numeric_limits<std::uint64_t>::max(),
            frame.imageAvailableSem,
            VK_NULL_HANDLE,
            &imageIndex
        ) };

        if(result == VK_ERROR_OUT_OF_DATE_KHR)
        {
            recreateSwapchain();
            return;
        }

        if(result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR)
            fatal("vkAcquireNextImageKHR failed");

        chk(vkResetFences(m_device, 1, &frame.inFlight));
        chk(vkResetCommandBuffer(frame.cmdBuffer, 0));

        VkCommandBufferBeginInfo cmdBufferBI{};
        cmdBufferBI.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        cmdBufferBI.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        chk(vkBeginCommandBuffer(frame.cmdBuffer, &cmdBufferBI));

        recordCommands(frame.cmdBuffer, m_swapchainImages.at(imageIndex), deltaTime);

        chk(vkEndCommandBuffer(frame.cmdBuffer));

        VkPipelineStageFlags waitStage{ VK_PIPELINE_STAGE_TRANSFER_BIT };
        VkSubmitInfo submitInfo{};
        submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submitInfo.waitSemaphoreCount = 1;
        submitInfo.pWaitSemaphores = &frame.imageAvailableSem;
        submitInfo.pWaitDstStageMask = &waitStage;
        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = &frame.cmdBuffer;
        submitInfo.signalSemaphoreCount = 1;
        submitInfo.pSignalSemaphores = &m_renderFinishedSem.at(imageIndex);
        chk(vkQueueSubmit(m_queue, 1, &submitInfo, frame.inFlight));

        VkPresentInfoKHR presentInfo{};
        presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
        presentInfo.waitSemaphoreCount = 1;
        presentInfo.pWaitSemaphores = &m_renderFinishedSem.at(imageIndex);
        presentInfo.swapchainCount = 1;
        presentInfo.pSwapchains = &m_swapchain;
        presentInfo.pImageIndices = &imageIndex;

        result = vkQueuePresentKHR(m_queue, &presentInfo);

        if(result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR || m_framebufferResized)
        {
            m_framebufferResized = false;
            recreateSwapchain();
        }
        else if(result != VK_SUCCESS)
            fatal("vkQueuePresentKHR failed");

        m_frameIndex = (m_frameIndex + 1) % ::FRAMES_IN_FLIGHT;
    }
};

int main()
{
    try
    {
        App app{};
        app.run();
    }
    catch(...)
    {
        std::println("app has thrown an exception");
    }

    return 0;
}
