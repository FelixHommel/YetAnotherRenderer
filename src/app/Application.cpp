#include "Application.hpp"
#include "FrameContext.hpp"
#include "TestScene.hpp"
#include "VoxDocument.hpp"
#include "VoxPalette.hpp"
#include "VoxParser.hpp"
#include "graphics/Barrier.hpp"
#include "graphics/Device.hpp"
#include "graphics/Swapchain.hpp"
#include "graphics/Window.hpp"
#include "voxels/VoxelDefinitions.hpp"

#include <GLFW/glfw3.h>
#include <glm/geometric.hpp>
#include <glm/glm.hpp>
#include <spdlog/spdlog.h>
#include <vk_mem_alloc.h>
#include <vulkan/vulkan_core.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <format>
#include <string>
#include <vector>

#if !defined(SHADER_DIR)
#    define SHADER_DIR "."
#endif

namespace
{

constexpr auto CAMERA_START{ glm::vec3(214.f, 90.f, 64.f) };
constexpr auto CAMERA_TARGET{ glm::vec3(64.f, 30.f, 64.f) };

/// \brief Try to convert a .vox \ref yar::vox::Voxel to the engine compatible \ref yar::voxels::VoxelGrid format.
std::expected<yar::voxels::VoxelGrid, std::string> toVoxelGrid(const yar::vox::VoxDocument& document)
{
    const auto& model{ document.models.front() };

    if(model.size.x != model.size.y || model.size.x != model.size.z)
        return std::unexpected{ "Model dimensions are not cubic" };

    yar::voxels::VoxelGrid grid{
        .dimension = model.size.x,
        .voxels = std::vector<std::uint8_t>(static_cast<std::size_t>(model.size.x * model.size.x * model.size.x), 0),
    };

    // NOTE: .vox is z-up space -> need conversion to y-up space
    // TODO: Maybe make the conversion configurable behavior of the parser?
    for(const auto& v : model.voxels)
        grid.at(v.x, v.z, grid.dimension - 1 - v.y) = v.colorIndex;

    return grid;
}

/// \brief Try to convert a .vox \ref yar::vox::VoxPalette to the engine compatible \ref yar::voxels::ColorPalette format.
std::expected<yar::voxels::ColorPalette, std::string> toVoxelPalette(const yar::vox::VoxDocument& document)
{
    yar::voxels::ColorPalette palette;

    if(document.palette.size() != palette.size())
        return std::unexpected{ "Palette sizes do not match" };

    // NOTE: .vox color palettes are sRGB -> need conversion to linear RGB
    // TODO: Maybe make the conversion configurable behavior of the parser?
    for(std::size_t idx{ 0 }; const auto& color : document.palette)
    {
        glm::vec4 linear{ glm::normalize(glm::vec4{ color }) };
        for(int channel{ 0 }; channel < glm::vec4::length(); ++channel)
        {
            // NOLINTBEGIN(*-magic-numbers): The numbers are magic, but that is the nature of the color conversion
            linear[channel] = linear[channel] <= 0.04045f ? linear[channel] / 12.92f
                                                          : std::powf((linear[channel] + 0.055f) / 1.055f, 2.4f);
            // NOLINTEND(*-magic-numbers)
        }

        palette.at(idx++) = linear;
    }

    return palette;
}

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
    m_frames.reserve(FRAMES_IN_FLIGHT);
    for(std::uint32_t i{ 0 }; i < FRAMES_IN_FLIGHT; ++i)
        m_frames.emplace_back(m_device);

    m_camera.setPosition(::CAMERA_START);
    m_camera.lookAt(::CAMERA_TARGET);

    if(const auto voxDoc{ yar::vox::parseVoxFromFile(std::filesystem::path(YAR_RESOURCES) / "vox/demo.vox") }; !voxDoc)
        spdlog::error("Failed to load vox file: {}", voxDoc.error().message);
    else
    {
        if(const auto voxGrid{ ::toVoxelGrid(*voxDoc) }; !voxGrid)
            spdlog::error("Failed to convert to VoxelGrid: {}", voxGrid.error());
        else
            m_renderer.setGrid(*voxGrid);

        if(const auto voxPalette{ ::toVoxelPalette(*voxDoc) }; !voxPalette)
            spdlog::error("Failed to convert to ColorPalette: {}", voxPalette.error());
        else
            m_renderer.setPalette(*voxPalette);
    }
}

Application::~Application()
{
    vkDeviceWaitIdle(m_device.handle());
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

        if(glfwWindowShouldClose(m_window.handle()) == GLFW_TRUE)
            break;
    }

    vkDeviceWaitIdle(m_device.handle());
    m_swapchain.recreate(extent);
    m_renderer.resize(m_swapchain.extent());
}

void Application::recordCommands(VkCommandBuffer cmdBuffer, VkImage swapchainImage, VkQueryPool queryPool)
{
    m_renderer.render(cmdBuffer, m_camera, queryPool);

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
    frame.waitForGPU();
    logDispatchTime(frame.queryPool());


    const auto [imageIndex, acquireStatus]{ m_swapchain.acquire(frame.imageAvailable()) };
    if(acquireStatus == yar::Swapchain::Status::OutOfDate)
    {
        onResize();
        return;
    }

    frame.begin();
    recordCommands(frame.commandBuffer(), m_swapchain.image(imageIndex), frame.queryPool());
    frame.end();

    frame.submit(m_device.queue(), VK_PIPELINE_STAGE_TRANSFER_BIT, m_swapchain.renderFinishedSemaphore(imageIndex));

    if(m_swapchain.present(imageIndex) != yar::Swapchain::Status::Ok || m_window.wasResized())
    {
        m_window.resetResizedFlag();
        onResize();
    }

    m_frameIndex = (m_frameIndex + 1) % FRAMES_IN_FLIGHT;
}

void Application::logDispatchTime(VkQueryPool queryPool)
{
    std::array<std::uint64_t, 2> timestamps{};
    vkGetQueryPoolResults(
        m_device.handle(),
        queryPool,
        0,
        static_cast<std::uint32_t>(timestamps.size()),
        sizeof(std::uint64_t) * timestamps.size(),
        timestamps.data(),
        sizeof(std::uint64_t),
        VK_QUERY_RESULT_64_BIT
    );

    // NOLINTBEGIN(*-magic-numbers)
    spdlog::info(
        "Dispatch time: {:6f}ms",
        static_cast<float>(timestamps.at(1) - timestamps.at(0)) * m_device.physicalDeviceProps().limits.timestampPeriod
            / 1e6f
    );
    // NOLINTEND(*-magic-numbers)
}

