#include "VoxelRenderer.hpp"
#include "FatalFailure.hpp"
#include "graphics/Barrier.hpp"
#include "graphics/Buffer.hpp"
#include "graphics/ComputePipeline.hpp"
#include "graphics/DescriptorPool.hpp"
#include "graphics/DescriptorSetLayout.hpp"
#include "graphics/DescriptorWriter.hpp"
#include "graphics/Device.hpp"
#include "graphics/Image.hpp"
#include "scene/Camera.hpp"
#include "voxels/VoxelDefinitions.hpp"

#include <glm/glm.hpp>
#include <vulkan/vulkan_core.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>

namespace
{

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

constexpr VkFormat OUTPUT_FORMAT{ VK_FORMAT_R8G8B8A8_UNORM };
constexpr std::uint32_t WORKGROUP_SIZE{ 8 };

struct PushConstants
{
    glm::vec4 camPos;
    glm::vec4 camFwd;
    glm::vec4 camRight;
    glm::vec4 camUp;
    glm::vec4 params; ///< x := tan(fovY / 2); y := aspect ratio
};

constexpr VkPushConstantRange PUSH_CONSTANT_RANGE{
    .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT,
    .offset = 0,
    .size = sizeof(PushConstants),
};

constexpr std::array<VkDescriptorSetLayoutBinding, 3> DESCRIPTOR_BINDINGS{
    bindings::computeBinding(bindings::OUTPUT, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE),
    bindings::computeBinding(bindings::VOXELS, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE),
    bindings::computeBinding(bindings::PALETTE, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER),
};

constexpr std::uint32_t divRoundUp(std::uint32_t value, std::uint32_t divisor)
{
    return (value + divisor - 1) / divisor;
}

} // namespace

namespace yar
{

VoxelRenderer::VoxelRenderer(
    const Device& device,
    const std::filesystem::path& shaderPath,
    const voxels::VoxelGrid& grid,
    const voxels::ColorPalette& palette,
    VkExtent2D outputExtent
)
    : m_device{ &device }
    , m_outputExtent{ outputExtent }
    , m_setLayout{ device, ::DESCRIPTOR_BINDINGS }
    , m_descriptorPool{ device, m_setLayout.poolSizes(1), 1 }
    , m_pipeline{ device, shaderPath, m_setLayout, ::PUSH_CONSTANT_RANGE }
    , m_descriptorSet{ m_descriptorPool.allocate(m_setLayout) }
{
    createVoxelImage(grid);
    createPalette(palette);
    createOutputImage();
    writeDescriptors();
}

void VoxelRenderer::resize(VkExtent2D outputExtent)
{
    m_outputExtent = outputExtent;

    createOutputImage();
    writeDescriptors();
}

void VoxelRenderer::render(VkCommandBuffer cmdBuffer, const Camera& camera, VkQueryPool queryPool) const
{
    imageBarrier(
        cmdBuffer,
        m_output.handle(),
        VK_IMAGE_LAYOUT_GENERAL,
        VK_IMAGE_LAYOUT_GENERAL,
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        0,
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
        VK_ACCESS_SHADER_WRITE_BIT
    );

    const float aspect{ static_cast<float>(m_outputExtent.width) / static_cast<float>(m_outputExtent.height) };
    const PushConstants pushConstants{
        .camPos = glm::vec4(camera.position(), 0.f),
        .camFwd = glm::vec4(camera.forward(), 0.f),
        .camRight = glm::vec4(camera.right(), 0.f),
        .camUp = glm::vec4(camera.up(), 0.f),
        .params = glm::vec4(std::tan(camera.fovY() * 0.5f), aspect, 0.f, 0.f),
    };

    m_pipeline.bind(cmdBuffer, m_descriptorSet);
    m_pipeline.pushConstants(cmdBuffer, pushConstants);

    vkCmdResetQueryPool(cmdBuffer, queryPool, 0, 2);
    vkCmdWriteTimestamp(cmdBuffer, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, queryPool, 0);
    vkCmdDispatch(
        cmdBuffer,
        ::divRoundUp(m_outputExtent.width, ::WORKGROUP_SIZE),
        ::divRoundUp(m_outputExtent.height, ::WORKGROUP_SIZE),
        1
    );
    vkCmdWriteTimestamp(cmdBuffer, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, queryPool, 1);

    imageBarrier(
        cmdBuffer,
        m_output.handle(),
        VK_IMAGE_LAYOUT_GENERAL,
        VK_IMAGE_LAYOUT_GENERAL,
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
        VK_ACCESS_SHADER_WRITE_BIT,
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        VK_ACCESS_TRANSFER_READ_BIT
    );
}

void VoxelRenderer::setGrid(const voxels::VoxelGrid& grid)
{
    createVoxelImage(grid);
    writeDescriptors();
}

void VoxelRenderer::setPalette(const voxels::ColorPalette& palette)
{
    createPalette(palette);
    writeDescriptors();
}

void VoxelRenderer::createVoxelImage(const voxels::VoxelGrid& grid)
{
    const auto dimension{ static_cast<std::size_t>(grid.dimension) };
    if(grid.voxels.size() != dimension * dimension * dimension)
        fatal("voxel grid data does not match its dimensions");

    Buffer staging{ *m_device, grid.voxels.size(), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, Buffer::MemoryUsage::HostVisible };
    staging.upload(grid.voxels);

    const VkExtent3D extent{ .width = grid.dimension, .height = grid.dimension, .depth = grid.dimension };
    m_voxels = Image(
        *m_device,
        VK_IMAGE_TYPE_3D,
        voxels::VOXEL_FORMAT,
        extent,
        VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT
    );

    VkCommandBuffer cmdBuffer{ m_device->beginOneTime() };

    imageBarrier(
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
    region.imageExtent = extent;

    vkCmdCopyBufferToImage(
        cmdBuffer, staging.handle(), m_voxels.handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region
    );

    imageBarrier(
        cmdBuffer,
        m_voxels.handle(),
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        VK_IMAGE_LAYOUT_GENERAL,
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        VK_ACCESS_TRANSFER_WRITE_BIT,
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
        VK_ACCESS_SHADER_READ_BIT
    );

    m_device->endOneTime(cmdBuffer);
}

void VoxelRenderer::createPalette(const voxels::ColorPalette& palette)
{
    m_palette = Buffer(
        *m_device, sizeof(voxels::ColorPalette), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, Buffer::MemoryUsage::HostVisible
    );
    m_palette.upload(palette);
}

void VoxelRenderer::createOutputImage()
{
    m_output = Image(
        *m_device,
        VK_IMAGE_TYPE_2D,
        ::OUTPUT_FORMAT,
        { .width = m_outputExtent.width, .height = m_outputExtent.height, .depth = 1 },
        VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
        VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT
    );

    VkCommandBuffer cmdBuffer{ m_device->beginOneTime() };

    imageBarrier(
        cmdBuffer,
        m_output.handle(),
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_GENERAL,
        VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
        0,
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
        VK_ACCESS_SHADER_WRITE_BIT
    );

    m_device->endOneTime(cmdBuffer);
}

void VoxelRenderer::writeDescriptors()
{
    DescriptorWriter{}
        .storageImage(bindings::OUTPUT, m_output.descriptorInfo())
        .storageImage(bindings::VOXELS, m_voxels.descriptorInfo())
        .uniformBuffer(bindings::PALETTE, m_palette.descriptorInfo())
        .update(*m_device, m_descriptorSet);
}

} // namespace yar
