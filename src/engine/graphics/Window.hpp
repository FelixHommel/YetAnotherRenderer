#pragma once

#include "FatalFailure.hpp"

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <vulkan/vulkan_core.h>

#include <memory>
#include <string>

namespace yar
{

class Window
{
public:
    Window(int width, int height, std::string title);
    ~Window() = default;

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;
    Window(Window&&) noexcept = delete;
    Window& operator=(Window&&) noexcept = delete;

    [[nodiscard]] GLFWwindow* handle() noexcept { return m_window.get(); }
    [[nodiscard]] GLFWwindow* handle() const noexcept { return m_window.get(); }
    [[nodiscard]] bool wasResized() const noexcept { return m_wasResized; }
    [[nodiscard]] VkExtent2D framebufferExtent() const;

    void resetResizedFlag() { m_wasResized = false; }

    void createWindowSurface(VkInstance instance, VkSurfaceKHR* surface) const;

private:
    struct GlfwGuard
    {
        GlfwGuard()
        {
            if(glfwInit() != GLFW_TRUE)
                fatal("Failed to initialize GLFW");
        }

        ~GlfwGuard() { glfwTerminate(); }

        GlfwGuard(const GlfwGuard&) = delete;
        GlfwGuard& operator=(const GlfwGuard&) = delete;
        GlfwGuard(GlfwGuard&&) noexcept = delete;
        GlfwGuard& operator=(GlfwGuard&&) noexcept = delete;
    };

    struct GlfwWindowDeleter
    {
        void operator()(GLFWwindow* window) { glfwDestroyWindow(window); }
    };

    GlfwGuard m_glfwGuard;
    std::unique_ptr<GLFWwindow, GlfwWindowDeleter> m_window{ nullptr };
    bool m_wasResized{ false };
};

} // namespace yar

