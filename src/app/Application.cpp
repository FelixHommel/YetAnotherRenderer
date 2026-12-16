#include "Application.hpp"
#include "VulkanCheck.hpp"
#include "graphics/Buffer.hpp"
#include "graphics/ComputePipeline.hpp"
#include "graphics/DescriptorWriter.hpp"
#include "graphics/Device.hpp"
#include "graphics/Image.hpp"
#include "graphics/Swapchain.hpp"
#include "graphics/Window.hpp"
#include "voxels/VoxelDefinitions.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <vector>

#include <GLFW/glfw3.h>
#include <glm/geometric.hpp>
#include <glm/glm.hpp>
#include <glm/trigonometric.hpp>
#include <vk_mem_alloc.h>
#include <vulkan/vulkan_core.h>

namespace
{

constexpr auto COLORS_PER_PALETTE{ 256uz };
constexpr std::uint32_t GRID_DIM{ 128 }; ///< The voxel grid has a dimension of GRID_DIM^3
constexpr VkFormat OUTPUT_FORMAT{ VK_FORMAT_R8G8B8A8_UNORM };

using ColorPalette = std::array<glm::vec4, COLORS_PER_PALETTE>;

constexpr VkDeviceSize PALETTE_BYTES{ sizeof(ColorPalette) };

std::vector<std::uint8_t> makeScene()
{
    std::vector<std::uint8_t> voxels(static_cast<std::size_t>(GRID_DIM * GRID_DIM * GRID_DIM), 0);

    const auto at{ [&voxels](std::size_t x, std::size_t y, std::size_t z) -> std::uint8_t& {
        return voxels.at(x + (static_cast<std::size_t>(GRID_DIM) * (y + (static_cast<std::size_t>(GRID_DIM) * z))));
    } };

    // NOLINTBEGIN(readability-magic-numbers): For the purpose of generating a color palette magic numbers are fine.
    for(std::size_t z{ 0 }; z < GRID_DIM; ++z)
    {
        for(std::size_t y{ 0 }; y < GRID_DIM; ++y)
        {
            for(std::size_t x{ 0 }; x < GRID_DIM; ++x)
            {
                // Make a checkered ground
                if(y < 8)
                    at(x, y, z) = ((((x / 8) + (z / 8)) & 1) != 0u) ? 1 : 2;

                const float dx{ static_cast<float>(x) - 64.f };
                const float dy{ static_cast<float>(y) - 64.f };
                const float dz{ static_cast<float>(z) - 64.f };

                // Make a sphere
                if((dx * dx) + (dy * dy) + (dz * dz) < (24.f * 24.f))
                    at(x, y, z) = 3;

                // Make a pillar
                if(x > 100 && x < 110 && z > 20 && z < 30 && y < 50)
                    at(x, y, z) = 4;
            }
        }
    }
    // NOLINTEND(readability-magic-numbers)

    return voxels;
}

ColorPalette makePalette()
{
    ColorPalette result;

    // NOLINTBEGIN(readability-magic-numbers): For the purpose of generating a color palette magic numbers are fine.
    for(std::size_t i{ 0 }; i < COLORS_PER_PALETTE; ++i)
    {
        result.at(i)[0] = result.at(i)[1] = result.at(i)[2] = 0.5f;
        result.at(i)[3] = 1.f;
    }

    const auto set{ [&result](std::size_t i, float r, float g, float b) {
        result.at(i)[0] = r;
        result.at(i)[1] = g;
        result.at(i)[2] = b;
    } };

    set(1, 0.3f, 0.3f, 0.32f);
    set(2, 0.45f, 0.45f, 0.48f);
    set(3, 0.85f, 0.2f, 0.15f);
    set(4, 0.9f, 0.75f, 0.2f);
    // NOLINTEND(readability-magic-numbers)

    return result;
}

void imageBarrier(
    VkCommandBuffer cmdBuffer,
    VkImage img,
    VkImageLayout oldLayout,
    VkImageLayout newLayout,
    VkPipelineStageFlags srcStage,
    VkAccessFlags srcAccess,
    VkPipelineStageFlags dstStage,
    VkAccessFlags dstAccess
)
{
    VkImageMemoryBarrier barrier;
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.pNext = nullptr;
    barrier.oldLayout = oldLayout;
    barrier.newLayout = newLayout;
    barrier.srcAccessMask = srcAccess;
    barrier.dstAccessMask = dstAccess;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = img;
    barrier.subresourceRange = {
        .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
        .baseMipLevel = 0,
        .levelCount = 1,
        .baseArrayLayer = 0,
        .layerCount = 1,
    };

    vkCmdPipelineBarrier(cmdBuffer, srcStage, dstStage, 0, 0, nullptr, 0, nullptr, 1, &barrier);
}

} // namespace

Application::Application()
{
    createCommandObjects();
    createVoxelResources();
    createOutputImage();
    writeDescriptors();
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
    constexpr auto MS_FRAME_MOD{ 1000.0 };

    double lastTime{ glfwGetTime() };
    int frameCount{ 0 };

    while(glfwWindowShouldClose(m_window.handle()) != GLFW_TRUE)
    {
        glfwPollEvents();

        if(glfwGetKey(m_window.handle(), GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(m_window.handle(), GLFW_TRUE);

        ++frameCount;
        const double now{ glfwGetTime() };

        drawFrame(static_cast<float>(now));

        if(now - lastTime >= 0.5)
        {
            std::array<char, 128> titleBuffer{}; // NOLINT(readability-magic-numbers)
            std::snprintf(
                titleBuffer.data(),
                titleBuffer.size(),
                "voxel compute - %.1f ms/frame (%d fps)",
                MS_FRAME_MOD * (now - lastTime) / frameCount,
                static_cast<int>(frameCount / (now - lastTime))
            );

            glfwSetWindowTitle(m_window.handle(), titleBuffer.data());

            lastTime = now;
            frameCount = 0;
        }
    }

    vkDeviceWaitIdle(m_device.handle());
}

void Application::createCommandObjects()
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

void Application::createVoxelResources()
{
    std::vector<std::uint8_t> scene{ ::makeScene() };

    yar::Buffer staging{
        yar::Buffer(m_device, scene.size(), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, yar::Buffer::MemoryUsage::HostVisible)
    };

    staging.upload(scene);

    m_voxels = yar::Image(
        m_device,
        VK_IMAGE_TYPE_3D,
        yar::voxels::VOXEL_FORMAT,
        { .width = ::GRID_DIM, .height = ::GRID_DIM, .depth = ::GRID_DIM },
        VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT
    );

    VkCommandBuffer cmdBuffer{ m_device.beginOneTime() };

    ::imageBarrier(
        cmdBuffer,
        m_voxels.handle(),
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
        0,
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        VK_ACCESS_TRANSFER_WRITE_BIT
    );

    VkBufferImageCopy region{};
    region.imageSubresource = {
        .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
        .mipLevel = 0,
        .baseArrayLayer = 0,
        .layerCount = 1,
    };
    region.imageExtent = { .width = ::GRID_DIM, .height = ::GRID_DIM, .depth = ::GRID_DIM };
    vkCmdCopyBufferToImage(
        cmdBuffer, staging.handle(), m_voxels.handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region
    );

    ::imageBarrier(
        cmdBuffer,
        m_voxels.handle(),
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        VK_IMAGE_LAYOUT_GENERAL,
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        VK_ACCESS_TRANSFER_WRITE_BIT,
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
        VK_ACCESS_SHADER_READ_BIT
    );

    m_device.endOneTime(cmdBuffer);

    m_palette = yar::Buffer(
        m_device, ::PALETTE_BYTES, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, yar::Buffer::MemoryUsage::HostVisible
    );

    m_palette.upload(makePalette());
}

void Application::createOutputImage()
{
    const auto extent{ m_swapchain.extent() };

    m_output = yar::Image(
        m_device,
        VK_IMAGE_TYPE_2D,
        ::OUTPUT_FORMAT,
        { .width = extent.width, .height = extent.height, .depth = 1 },
        VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
        VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT
    );

    VkCommandBuffer cmdBuffer{ m_device.beginOneTime() };

    ::imageBarrier(
        cmdBuffer,
        m_output.handle(),
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_GENERAL,
        VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
        0,
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
        VK_ACCESS_SHADER_WRITE_BIT
    );

    m_device.endOneTime(cmdBuffer);
}

void Application::writeDescriptors()
{
    yar::DescriptorWriter{}
        .storageImage(bindings::OUTPUT, m_output.descriptorInfo())
        .storageImage(bindings::VOXELS, m_voxels.descriptorInfo())
        .uniformBuffer(bindings::PALETTE, m_palette.descriptorInfo())
        .update(m_device, m_descriptorSet);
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

    createOutputImage();
    writeDescriptors();
}

void Application::recordCommands(VkCommandBuffer cmdBuffer, VkImage swapchainImage, float deltaTime)
{
    constexpr auto center{ glm::vec3(64.f, 30.f, 64.f) };
    const glm::vec3 pos{ center
                         + glm::vec3(std::cos(deltaTime * 0.4f) * 150.f, 60.f, std::sin(deltaTime * 0.4f) * 150.f) };
    const glm::vec3 fwd{ glm::normalize(center - pos) };
    const glm::vec3 right{ glm::normalize(glm::cross(fwd, glm::vec3(0.f, 1.f, 0.f))) };
    const glm::vec3 up{ glm::cross(right, fwd) };

    const auto extent{ m_swapchain.extent() };

    const PushConstants pushConstants{
        .camPos = glm::vec4(pos, 0.f),
        .camFwd = glm::vec4(fwd, 0.f),
        .camRight = glm::vec4(right, 0.f),
        .camUp = glm::vec4(up, 0.f),
        .params = glm::vec4(
            std::tan(glm::radians(60.f) * 0.5f),
            (static_cast<float>(extent.width) / static_cast<float>(extent.height)),
            0.f,
            0.f
        ),
    };

    m_pipeline.bind(cmdBuffer, m_descriptorSet);
    m_pipeline.pushConstants(cmdBuffer, pushConstants);

    // NOLINTNEXTLINE(readability-magic-numbers)
    vkCmdDispatch(cmdBuffer, (extent.width + 7) / 8, (extent.height + 7) / 8, 1);

    ::imageBarrier(
        cmdBuffer,
        m_output.handle(),
        VK_IMAGE_LAYOUT_GENERAL,
        VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
        VK_ACCESS_SHADER_WRITE_BIT,
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        VK_ACCESS_TRANSFER_READ_BIT
    );

    ::imageBarrier(
        cmdBuffer,
        swapchainImage,
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        0,
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        VK_ACCESS_TRANSFER_WRITE_BIT
    );

    VkImageBlit blit{};
    blit.srcSubresource = {
        .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
        .mipLevel = 0,
        .baseArrayLayer = 0,
        .layerCount = 1,
    };
    blit.dstSubresource = {
        .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
        .mipLevel = 0,
        .baseArrayLayer = 0,
        .layerCount = 1,
    };
    blit.srcOffsets[1] = {
        .x = static_cast<std::int32_t>(extent.width),
        .y = static_cast<std::int32_t>(extent.height),
        .z = 1,
    };
    blit.dstOffsets[1] = {
        .x = static_cast<std::int32_t>(extent.width),
        .y = static_cast<std::int32_t>(extent.height),
        .z = 1,
    };

    vkCmdBlitImage(
        cmdBuffer,
        m_output.handle(),
        VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
        swapchainImage,
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        1,
        &blit,
        VK_FILTER_NEAREST
    );

    ::imageBarrier(
        cmdBuffer,
        swapchainImage,
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        VK_ACCESS_TRANSFER_WRITE_BIT,
        VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
        0
    );
    ::imageBarrier(
        cmdBuffer,
        m_output.handle(),
        VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
        VK_IMAGE_LAYOUT_GENERAL,
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        0,
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
        VK_ACCESS_SHADER_WRITE_BIT
    );
}

void Application::drawFrame(float passedTime)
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

    recordCommands(frame.cmdBuffer, m_swapchain.image(imageIndex), passedTime);

    yar::chk(vkEndCommandBuffer(frame.cmdBuffer));

    const VkSemaphore& renderFinishedSem{ m_swapchain.renderFinishedSemaphore(imageIndex) };

    VkPipelineStageFlags waitStage{ VK_PIPELINE_STAGE_TRANSFER_BIT };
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

