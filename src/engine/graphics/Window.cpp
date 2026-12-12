#include "Window.hpp"
#include "FatalFailure.hpp"
#include "VulkanCheck.hpp"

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
    glfwTerminate();
}

void Window::createWindowSurface(VkInstance instance, VkSurfaceKHR* surface) const
{
    chk(glfwCreateWindowSurface(instance, m_window.get(), nullptr, surface));
}

} // namespace yar

