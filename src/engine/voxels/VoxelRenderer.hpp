#pragma once

#include "graphics/Buffer.hpp"
#include "graphics/ComputePipeline.hpp"
#include "graphics/DescriptorPool.hpp"
#include "graphics/DescriptorSetLayout.hpp"
#include "graphics/Device.hpp"
#include "graphics/Image.hpp"
#include "scene/Camera.hpp"
#include "voxels/VoxelDefinitions.hpp"

#include <vulkan/vulkan_core.h>

#include <filesystem>

namespace yar
{

class VoxelRenderer
{
public:
    VoxelRenderer(
        const Device& device,
        const std::filesystem::path& shaderPath,
        const voxels::VoxelGrid& grid,
        const voxels::ColorPalette& palette,
        VkExtent2D outputExtent
    );

    void resize(VkExtent2D outputExtent);
    void render(VkCommandBuffer cmdBuffer, const Camera& camera, VkQueryPool queryPool) const;

    [[nodiscard]] VkImage outputImage() const noexcept { return m_output.handle(); }
    [[nodiscard]] VkExtent2D outputExtent() const noexcept { return m_outputExtent; }

    void setGrid(const voxels::VoxelGrid& grid);
    void setPalette(const voxels::ColorPalette& palette);

private:
    const Device* m_device;
    VkExtent2D m_outputExtent;

    Image m_voxels;
    Image m_output;
    Buffer m_palette;

    DescriptorSetLayout m_setLayout;
    DescriptorPool m_descriptorPool;
    ComputePipeline m_pipeline;
    VkDescriptorSet m_descriptorSet;

    void createVoxelImage(const voxels::VoxelGrid& grid);
    void createPalette(const voxels::ColorPalette& palette);
    void createOutputImage();
    void writeDescriptors();
};

} // namespace yar

