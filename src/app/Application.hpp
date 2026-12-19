#pragma once

#include "graphics/Device.hpp"
#include "graphics/Instance.hpp"
#include "graphics/Surface.hpp"
#include "graphics/Swapchain.hpp"
#include "graphics/Window.hpp"
#include "input/Input.hpp"
#include "scene/Camera.hpp"
#include "scene/FlyCameraController.hpp"
#include "voxels/VoxelDefinitions.hpp"
#include "voxels/VoxelRenderer.hpp"

#include <glm/glm.hpp>
#include <vulkan/vulkan_core.h>

#include <array>
#include <cstdint>

class Application
{
public:
    Application();
    ~Application();

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;
    Application(Application&&) = delete;
    Application& operator=(Application&&) = delete;

    void run();

private:
    struct Frame
    {
        VkCommandBuffer cmdBuffer{ VK_NULL_HANDLE };
        VkSemaphore imageAvailableSem{ VK_NULL_HANDLE };
        VkFence inFlight{ VK_NULL_HANDLE };
    };

    static constexpr auto WINDOW_WIDTH{ 1280 };
    static constexpr auto WINDOW_HEIGHT{ 720 };
    static constexpr std::uint32_t FRAMES_IN_FLIGHT{ 2 };
    static inline const yar::Device::Requirements DEVICE_REQUIREMENTS{ .formats = { yar::voxels::VOXEL_FORMAT } };
    static constexpr yar::FlyCameraSettings CAMERA_SETTINGS{
        .moveSpeed = 30.f,
        .fastMultiplier = 4.f,
        .mouseSensitivity = 0.0025f,
    };

    yar::Window m_window{ WINDOW_WIDTH, WINDOW_HEIGHT, "voxel compute" };
    yar::Instance m_instance;
    yar::Surface m_surface{ m_instance, m_window };
    yar::Device m_device{ m_instance, m_surface, DEVICE_REQUIREMENTS };
    yar::Swapchain m_swapchain{ m_device, m_surface, m_window.framebufferExtent() };

    yar::Input m_input{ m_window };
    yar::Camera m_camera;
    yar::FlyCameraController m_cameraController{ CAMERA_SETTINGS };

    yar::VoxelRenderer m_renderer;

    std::array<Frame, FRAMES_IN_FLIGHT> m_frames;
    std::uint32_t m_frameIndex{ 0 };

    void createFrames();

    void update(float deltaTime);
    void onResize();
    void recordCommands(VkCommandBuffer cmdBuffer, VkImage swapchainImage);
    void drawFrame();
};

