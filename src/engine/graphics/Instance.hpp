#pragma once

#include <vulkan/vulkan_core.h>

namespace yar
{

/// \brief RAII-style wrapper for a \ref VkInstance object.
///
/// The \ref Instance class provides the \ref VkInstance and a debug messenger if validation layers are activated.
class Instance
{
public:
    Instance();
    ~Instance();

    Instance(const Instance&) = delete;
    Instance& operator=(const Instance&) = delete;
    Instance(Instance&& other) noexcept;
    Instance& operator=(Instance&& other) noexcept;

    [[nodiscard]] VkInstance handle() const { return m_instance; }
    [[nodiscard]] static auto apiVersion() noexcept { return API_VERSION; }

private:
    static constexpr auto API_VERSION{ VK_API_VERSION_1_4 };

    VkInstance m_instance{ VK_NULL_HANDLE };
    VkDebugUtilsMessengerEXT m_debugMessenger{ VK_NULL_HANDLE };

    void createDebugMessenger();

    void destroy();
};

} // namespace yar

