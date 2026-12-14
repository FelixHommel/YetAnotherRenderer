#include "Window.hpp"
#include "FatalFailure.hpp"
#include "VulkanCheck.hpp"
#include <cstdint>

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <vulkan/vulkan_core.h>

#include <memory>
#include <string>

namespace yar
{

Window::Window(int width, int height, std::string title)
{
    if(glfwInit() != GLFW_TRUE)
        fatal("Failed to initialize GLFW");

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

    m_window = std::unique_ptr<GLFWwindow, GlfwWindowDeleter>(
        glfwCreateWindow(width, height, title.c_str(), nullptr, nullptr), {}
    );
    glfwSetWindowUserPointer(m_window.get(), this);

    glfwSetFramebufferSizeCallback(m_window.get(), [](GLFWwindow* window, int, int) {
        static_cast<Window*>(glfwGetWindowUserPointer(window))->m_wasResized = true;
    });
}

Window::~Window()
{
    m_window.reset();

    glfwTerminate();
}

VkExtent2D Window::framebufferExtent() const
{
    int width{ 0 };
    int height{ 0 };
    glfwGetFramebufferSize(m_window.get(), &width, &height);

    return { .width = static_cast<std::uint32_t>(width), .height = static_cast<std::uint32_t>(height) };
}

void Window::createWindowSurface(VkInstance instance, VkSurfaceKHR* surface) const
{
    chk(glfwCreateWindowSurface(instance, m_window.get(), nullptr, surface));
}

} // namespace yar

