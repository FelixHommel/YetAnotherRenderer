#pragma once

#include "graphics/Instance.hpp"
#include "graphics/Window.hpp"

#include <vulkan/vulkan_core.h>

namespace yar
{

/// \brief RAII-style wrapper for a \ref VkSurfaceKHR object.
class Surface
{
public:
    Surface(const Instance& instance, const Window& window);
    ~Surface();

    Surface(const Surface&) = delete;
    Surface& operator=(const Surface&) = delete;
    Surface(Surface&& other) noexcept;
    Surface& operator=(Surface&& other) noexcept;

    [[nodiscard]] VkSurfaceKHR handle() const { return m_surface; }

private:
    VkInstance m_instance{ VK_NULL_HANDLE };

    VkSurfaceKHR m_surface{ VK_NULL_HANDLE };

    void destroy();
};

} // namespace yar

