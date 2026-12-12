#include "Instance.hpp"
#include "VulkanCheck.hpp"

#include <cstdint>
#include <cstring>
#include <iterator>
#include <utility>
#include <vector>

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <spdlog/spdlog.h>
#include <vulkan/vk_platform.h>
#include <vulkan/vulkan_core.h>

namespace
{

VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT severity,
    [[maybe_unused]] VkDebugUtilsMessageTypeFlagsEXT messageType,
    const VkDebugUtilsMessengerCallbackDataEXT* pData,
    [[maybe_unused]] void* pUserData
)
{
    if(severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT)
        spdlog::error("[validation] {}", pData->pMessage);

    return VK_FALSE;
}

} // namespace

namespace yar
{

Instance::Instance()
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
        spdlog::warn("Validation layers not found despite being requested");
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

    spdlog::trace("Successfully created a vulkan instance");

    if(validation)
        createDebugMessenger();
}

Instance::~Instance()
{
    destroy();
}

Instance::Instance(Instance&& other) noexcept
    : m_instance{ std::exchange(other.m_instance, VK_NULL_HANDLE) }
    , m_debugMessenger{ std::exchange(other.m_debugMessenger, VK_NULL_HANDLE) }
{}

Instance& Instance::operator=(Instance&& other) noexcept
{
    if(this == &other)
        return *this;

    destroy();

    m_instance = std::exchange(other.m_instance, VK_NULL_HANDLE);
    m_debugMessenger = std::exchange(other.m_debugMessenger, VK_NULL_HANDLE);

    return *this;
}

void Instance::createDebugMessenger()
{
    const auto create{ reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
        vkGetInstanceProcAddr(m_instance, "vkCreateDebugUtilsMessengerEXT")
    ) };

    if(create == nullptr)
    {
        spdlog::warn("Could not load the 'vkCreateDebugUtilsMessengerEXT' function");
        return;
    }

    VkDebugUtilsMessengerCreateInfoEXT debugMessengerCI{};
    debugMessengerCI.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
    debugMessengerCI.messageSeverity
        = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    debugMessengerCI.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT
                                 | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT
                                 | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
    debugMessengerCI.pfnUserCallback = ::debugCallback;

    create(m_instance, &debugMessengerCI, nullptr, &m_debugMessenger);
    spdlog::trace("Successfully set up validation layers and debug messenger");
}

void Instance::destroy()
{
    if(m_debugMessenger != VK_NULL_HANDLE)
    {
        const auto destroy{ reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(m_instance, "vkDestroyDebugUtilsMessengerEXT")
        ) };

        if(destroy != nullptr)
            destroy(m_instance, m_debugMessenger, nullptr);
    }

    vkDestroyInstance(m_instance, nullptr);
}

} // namespace yar

