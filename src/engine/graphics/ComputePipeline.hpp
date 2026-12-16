#pragma once

#include "graphics/DescriptorSetLayout.hpp"
#include "graphics/Device.hpp"
#include "utility/UniqueHandle.hpp"

#include <vulkan/vulkan_core.h>

#include <cstdint>
#include <filesystem>

namespace yar
{

/// \brief RAII-style wrapper for a compute \ref VkPipeline and its \ref VkPipelineLayout.
///
/// The pipeline uses a single descriptor set (set 0) and once push constant range.
class ComputePipeline
{
public:
    ComputePipeline(
        const Device& device,
        const std::filesystem::path& spirvPath,
        const DescriptorSetLayout& setLayout,
        VkPushConstantRange pushConstantRange
    );

    [[nodiscard]] VkPipeline handle() const noexcept { return m_pipeline.get(); }
    [[nodiscard]] VkPipelineLayout layout() const noexcept { return m_layout.get(); }

    void bind(VkCommandBuffer cmdBuffer, VkDescriptorSet set) const;

    template<typename T>
    void pushConstants(VkCommandBuffer cmdBuffer, const T& value) const
    {
        pushConstantRaw(cmdBuffer, &value, static_cast<std::uint32_t>(sizeof(T)));
    }

private:
    using UniquePipelineLayout = UniqueHandle<VkPipelineLayout, vkDestroyPipelineLayout>;
    using UniquePipeline = UniqueHandle<VkPipeline, vkDestroyPipeline>;
    using UniqueShaderModule = UniqueHandle<VkShaderModule, vkDestroyShaderModule>;

    VkShaderStageFlags m_pushStage;
    std::uint32_t m_pushSize;

    UniquePipelineLayout m_layout;
    UniquePipeline m_pipeline;

    void pushConstantRaw(VkCommandBuffer cmdBuffer, const void* data, std::uint32_t size) const;
};

} // namespace yar

