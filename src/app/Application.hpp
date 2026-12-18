#pragma once

#include "graphics/Buffer.hpp"
#include "graphics/ComputePipeline.hpp"
#include "graphics/DescriptorPool.hpp"
#include "graphics/DescriptorSetLayout.hpp"
#include "graphics/Device.hpp"
#include "graphics/Image.hpp"
#include "graphics/Instance.hpp"
#include "graphics/Surface.hpp"
#include "graphics/Swapchain.hpp"
#include "graphics/Window.hpp"
#include "voxels/VoxelDefinitions.hpp"

#include <array>
#include <cstdint>
#include <filesystem>

#include <glm/glm.hpp>
#include <vulkan/vulkan_core.h>

#if !defined(SHADER_DIR)
#    define SHADER_DIR "."
#endif

namespace bindings
{

constexpr VkDescriptorSetLayoutBinding computeBinding(std::uint32_t binding, VkDescriptorType type)
{
    return {
        .binding = binding,
        .descriptorType = type,
        .descriptorCount = 1,
        .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT,
        .pImmutableSamplers = nullptr,
    };
}

constexpr std::uint32_t OUTPUT{ 0 };
constexpr std::uint32_t VOXELS{ 1 };
constexpr std::uint32_t PALETTE{ 2 };

} // namespace bindings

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
    struct PushConstants
    {
        glm::vec4 camPos;
        glm::vec4 camFwd;
        glm::vec4 camRight;
        glm::vec4 camUp;
        glm::vec4 params; ///< x := tan(fovY / 2); y := aspect ratio
    };

    struct Frame
    {
        VkCommandBuffer cmdBuffer{ VK_NULL_HANDLE };
        VkSemaphore imageAvailableSem{ VK_NULL_HANDLE };
        VkFence inFlight{ VK_NULL_HANDLE };
    };

    static constexpr auto WINDOW_WIDTH{ 1280 };
    static constexpr auto WINDOW_HEIGHT{ 720 };
    static inline const yar::Device::Requirements DEVICE_REQUIREMENTS{ .formats = { yar::voxels::VOXEL_FORMAT } };
    static constexpr std::uint32_t FRAMES_IN_FLIGHT{ 2 };
    static constexpr std::array<VkDescriptorSetLayoutBinding, 3> DESCRIPTOR_BINDINGS{
        bindings::computeBinding(bindings::OUTPUT, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE),
        bindings::computeBinding(bindings::VOXELS, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE),
        bindings::computeBinding(bindings::PALETTE, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER),
    };
    static constexpr VkPushConstantRange PUSH_CONSTANT_RANGE{
        .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT,
        .offset = 0,
        .size = sizeof(PushConstants),
    };

    yar::Window m_window{ WINDOW_WIDTH, WINDOW_HEIGHT, "voxel compute" };
    yar::Instance m_instance;
    yar::Surface m_surface{ m_instance, m_window };
    yar::Device m_device{ m_instance, m_surface, DEVICE_REQUIREMENTS };
    yar::Swapchain m_swapchain{ m_device, m_surface, m_window.framebufferExtent() };

    // App
    std::array<Frame, FRAMES_IN_FLIGHT> m_frames;
    std::uint32_t m_frameIndex{ 0 };

    yar::Image m_voxels;
    yar::Image m_output;
    yar::Buffer m_palette;

    yar::DescriptorSetLayout m_setLayout{ m_device, DESCRIPTOR_BINDINGS };
    yar::DescriptorPool m_descriptorPool{ m_device, m_setLayout.poolSizes(1), 1 };
    yar::ComputePipeline m_pipeline{
        m_device, std::filesystem::path(SHADER_DIR) / "voxel.comp.spv", m_setLayout, PUSH_CONSTANT_RANGE
    };
    VkDescriptorSet m_descriptorSet{ m_descriptorPool.allocate(m_setLayout) };

    void createCommandObjects();
    void createVoxelResources();
    void createOutputImage();
    void writeDescriptors();

    void onResize();
    void recordCommands(VkCommandBuffer cmdBuffer, VkImage swapchainImage, float deltaTime);
    void drawFrame(float passedTime);
};
