#include "Application.hpp"
#include "TestScene.hpp"
#include "VulkanCheck.hpp"
#include "graphics/Barrier.hpp"
#include "graphics/Device.hpp"
#include "graphics/Swapchain.hpp"
#include "graphics/Window.hpp"

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <vk_mem_alloc.h>
#include <vulkan/vulkan_core.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <format>
#include <limits>

#if !defined(SHADER_DIR)
#    define SHADER_DIR "."
#endif

namespace
{

constexpr auto CAMERA_START{ glm::vec3(214.f, 90.f, 64.f) };
constexpr auto CAMERA_TARGET{ glm::vec3(64.f, 30.f, 64.f) };

} // namespace

Application::Application()
    : m_renderer{
        m_device,
        std::filesystem::path(SHADER_DIR) / "voxel.comp.spv",
        makeTestGrid(),
        makeTestPalette(),
        m_swapchain.extent(),
    }
{
    m_camera.setPosition(::CAMERA_START);
    m_camera.lookAt(::CAMERA_TARGET);

    createFrames();
}

Application::~Application()
{
    vkDeviceWaitIdle(m_device.handle());

    for(auto& frame : m_frames)
    {
        vkDestroySemaphore(m_device.handle(), frame.imageAvailableSem, nullptr);
        vkDestroyFence(m_device.handle(), frame.inFlight, nullptr);
    }
}

void Application::run()
{
    constexpr auto TITLE_UPDATE_INTERVAL{ 0.5 };
    constexpr auto MS_PER_SECOND{ 1000.0 };
    constexpr auto MAX_DELTA_TIME{ 0.1f };

    double lastTime{ glfwGetTime() };
    double lastTitleUpdate{ lastTime };
    int frameCount{ 0 };

    while(glfwWindowShouldClose(m_window.handle()) != GLFW_TRUE)
    {
        glfwPollEvents();
        m_input.update();

        const double now{ glfwGetTime() };
        update(std::min(static_cast<float>(now - lastTime), MAX_DELTA_TIME));
        lastTime = now;

        drawFrame();
        ++frameCount;

        if(const double elapsed{ now - lastTitleUpdate }; elapsed >= TITLE_UPDATE_INTERVAL)
        {
            const auto title{ std::format(
                "voxel compute - {:.1f} ms/frame ({} fps)",
                MS_PER_SECOND * elapsed / frameCount,
                static_cast<int>(frameCount / elapsed)
            ) };
            glfwSetWindowTitle(m_window.handle(), title.c_str());

            lastTitleUpdate = now;
            frameCount = 0;
        }
    }

    vkDeviceWaitIdle(m_device.handle());
}

void Application::createFrames()
{
    std::array<VkCommandBuffer, FRAMES_IN_FLIGHT> cmdBuffers{};
    VkCommandBufferAllocateInfo cmdBufferAI{};
    cmdBufferAI.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    cmdBufferAI.commandPool = m_device.commandPool();
    cmdBufferAI.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cmdBufferAI.commandBufferCount = static_cast<std::uint32_t>(cmdBuffers.size());
    yar::chk(vkAllocateCommandBuffers(m_device.handle(), &cmdBufferAI, cmdBuffers.data()));

    VkSemaphoreCreateInfo semaphoreCI{};
    semaphoreCI.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

    VkFenceCreateInfo fenceCI{};
    fenceCI.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fenceCI.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    for(std::size_t i{ 0 }; i < m_frames.size(); ++i)
    {
        m_frames.at(i).cmdBuffer = cmdBuffers.at(i);
        yar::chk(vkCreateSemaphore(m_device.handle(), &semaphoreCI, nullptr, &m_frames.at(i).imageAvailableSem));
        yar::chk(vkCreateFence(m_device.handle(), &fenceCI, nullptr, &m_frames.at(i).inFlight));
    }
}

void Application::update(float deltaTime)
{
    if(m_input.keyPresed(GLFW_KEY_ESCAPE))
        glfwSetWindowShouldClose(m_window.handle(), GLFW_TRUE);

    if(m_input.keyPresed(GLFW_KEY_TAB))
        m_input.setCaptureMouse(!m_input.mouseCaptured());

    m_cameraController.update(m_camera, m_input, deltaTime);
}

void Application::onResize()
{
    auto extent{ m_window.framebufferExtent() };

    while(extent.width == 0 || extent.height == 0)
    {
        glfwWaitEvents();
        extent = m_window.framebufferExtent();
    }

    vkDeviceWaitIdle(m_device.handle());
    m_swapchain.recreate(extent);
    m_renderer.resize(m_swapchain.extent());
}

void Application::recordCommands(VkCommandBuffer cmdBuffer, VkImage swapchainImage)
{
    m_renderer.render(cmdBuffer, m_camera);

    yar::imageBarrier(
        cmdBuffer,
        swapchainImage,
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        0,
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        VK_ACCESS_TRANSFER_WRITE_BIT
    );

    const auto srcExtent{ m_renderer.outputExtent() };
    const auto dstExtent{ m_swapchain.extent() };

    VkImageBlit blit{};
    blit.srcSubresource = {
        .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
        .mipLevel = 0,
        .baseArrayLayer = 0,
        .layerCount = 1,
    };
    blit.dstSubresource = blit.srcSubresource;
    blit.srcOffsets[1] = {
        .x = static_cast<std::int32_t>(srcExtent.width),
        .y = static_cast<std::int32_t>(srcExtent.height),
        .z = 1,
    };
    blit.dstOffsets[1] = {
        .x = static_cast<std::int32_t>(dstExtent.width),
        .y = static_cast<std::int32_t>(dstExtent.height),
        .z = 1,
    };

    vkCmdBlitImage(
        cmdBuffer,
        m_renderer.outputImage(),
        VK_IMAGE_LAYOUT_GENERAL,
        swapchainImage,
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        1,
        &blit,
        VK_FILTER_NEAREST
    );

    yar::imageBarrier(
        cmdBuffer,
        swapchainImage,
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        VK_ACCESS_TRANSFER_WRITE_BIT,
        VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
        0
    );
}

void Application::drawFrame()
{
    auto& frame{ m_frames.at(m_frameIndex) };
    yar::chk(
        vkWaitForFences(m_device.handle(), 1, &frame.inFlight, VK_TRUE, std::numeric_limits<std::uint64_t>::max())
    );

    const auto [imageIndex, acquireStatus]{ m_swapchain.acquire(frame.imageAvailableSem) };
    if(acquireStatus == yar::Swapchain::Status::OutOfDate)
    {
        onResize();
        return;
    }

    yar::chk(vkResetFences(m_device.handle(), 1, &frame.inFlight));
    yar::chk(vkResetCommandBuffer(frame.cmdBuffer, 0));

    VkCommandBufferBeginInfo cmdBufferBI{};
    cmdBufferBI.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    cmdBufferBI.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    yar::chk(vkBeginCommandBuffer(frame.cmdBuffer, &cmdBufferBI));

    recordCommands(frame.cmdBuffer, m_swapchain.image(imageIndex));

    yar::chk(vkEndCommandBuffer(frame.cmdBuffer));

    const VkSemaphore& renderFinishedSem{ m_swapchain.renderFinishedSemaphore(imageIndex) };

    constexpr VkPipelineStageFlags waitStage{ VK_PIPELINE_STAGE_TRANSFER_BIT };
    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.waitSemaphoreCount = 1;
    submitInfo.pWaitSemaphores = &frame.imageAvailableSem;
    submitInfo.pWaitDstStageMask = &waitStage;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &frame.cmdBuffer;
    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pSignalSemaphores = &renderFinishedSem;
    yar::chk(vkQueueSubmit(m_device.queue(), 1, &submitInfo, frame.inFlight));

    if(m_swapchain.present(imageIndex) != yar::Swapchain::Status::Ok || m_window.wasResized())
    {
        m_window.resetResizedFlag();
        onResize();
    }

    m_frameIndex = (m_frameIndex + 1) % FRAMES_IN_FLIGHT;
}

