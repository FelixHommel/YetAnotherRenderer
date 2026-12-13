#include "Surface.hpp"

#include "graphics/Instance.hpp"
#include "graphics/Window.hpp"

#include <spdlog/spdlog.h>
#include <vulkan/vulkan_core.h>

#include <utility>

namespace yar
{

Surface::Surface(const Instance& instance, const Window& window) : m_instance{ instance.handle() }
{
    window.createWindowSurface(m_instance, &m_surface);

    spdlog::trace("Successfully created a surface");
}

Surface::~Surface()
{
    destroy();
}

Surface::Surface(Surface&& other) noexcept
    : m_instance{ std::exchange(other.m_instance, VK_NULL_HANDLE) }
    , m_surface{ std::exchange(other.m_surface, VK_NULL_HANDLE) }
{}

Surface& Surface::operator=(Surface&& other) noexcept
{
    if(this == &other)
        return *this;

    destroy();

    m_instance = std::exchange(other.m_instance, VK_NULL_HANDLE);
    m_surface = std::exchange(other.m_surface, VK_NULL_HANDLE);

    return *this;
}

void Surface::destroy()
{
    if(m_surface != VK_NULL_HANDLE)
        vkDestroySurfaceKHR(m_instance, m_surface, nullptr);
}

} // namespace yar

