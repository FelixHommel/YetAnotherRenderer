#include "ComputePipeline.hpp"
#include "FatalFailure.hpp"
#include "VulkanCheck.hpp"
#include "graphics/DescriptorSetLayout.hpp"
#include "graphics/Device.hpp"
#include "utility/UniqueHandle.hpp"

#include <spdlog/spdlog.h>
#include <vulkan/vulkan_core.h>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>

namespace
{

std::vector<std::uint32_t> readSpirv(const std::filesystem::path& filepath)
{
    std::ifstream fstream{ filepath, std::ios::binary | std::ios::ate };

    if(!fstream)
    {
        spdlog::error("Cannot open shader file: {}", filepath.string());
        yar::fatal("Did the shader compile?");
    }

    const std::size_t bytes{ static_cast<std::size_t>(fstream.tellg()) };
    std::vector<std::uint32_t> code((bytes + 3) / 4); // NOLINT(readability-magic-numbers)
    fstream.seekg(0);
    fstream.read(reinterpret_cast<char*>(code.data()), static_cast<std::streamsize>(bytes));

    return code;
}


} // namespace

namespace yar
{

ComputePipeline::ComputePipeline(
    const Device& device,
    const std::filesystem::path& spirvPath,
    const DescriptorSetLayout& setLayout,
    VkPushConstantRange pushConstantRange
)
    : m_pushStage{ pushConstantRange.stageFlags }, m_pushSize{ pushConstantRange.size }
{
    VkDescriptorSetLayout setLayoutHandle{ setLayout.handle() };

    VkPipelineLayoutCreateInfo pipelineLayoutCI{};
    pipelineLayoutCI.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipelineLayoutCI.setLayoutCount = 1;
    pipelineLayoutCI.pSetLayouts = &setLayoutHandle;
    pipelineLayoutCI.pushConstantRangeCount = 1;
    pipelineLayoutCI.pPushConstantRanges = &pushConstantRange;

    VkPipelineLayout pipelineLayout{ VK_NULL_HANDLE };
    chk(vkCreatePipelineLayout(device.handle(), &pipelineLayoutCI, nullptr, &pipelineLayout));
    m_layout = UniquePipelineLayout{ pipelineLayout, device.handle() };

    const auto spirv{ ::readSpirv(spirvPath) };
    VkShaderModuleCreateInfo shaderModuleCI{};
    shaderModuleCI.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    shaderModuleCI.codeSize = spirv.size() * sizeof(std::uint32_t);
    shaderModuleCI.pCode = spirv.data();

    VkShaderModule rawShaderModule{ VK_NULL_HANDLE };
    chk(vkCreateShaderModule(device.handle(), &shaderModuleCI, nullptr, &rawShaderModule));
    const UniqueShaderModule shaderModule{ rawShaderModule, device.handle() };

    VkPipelineShaderStageCreateInfo computeStageCI{};
    computeStageCI.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    computeStageCI.stage = VK_SHADER_STAGE_COMPUTE_BIT;
    computeStageCI.module = shaderModule.get();
    computeStageCI.pName = "main";

    VkComputePipelineCreateInfo computePipelineCI{};
    computePipelineCI.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
    computePipelineCI.stage = computeStageCI;
    computePipelineCI.layout = m_layout.get();

    VkPipeline pipeline{ VK_NULL_HANDLE };
    chk(vkCreateComputePipelines(device.handle(), VK_NULL_HANDLE, 1, &computePipelineCI, nullptr, &pipeline));
    m_pipeline = UniquePipeline{ pipeline, device.handle() };
}

void ComputePipeline::bind(VkCommandBuffer cmdBuffer, VkDescriptorSet set) const
{
    vkCmdBindPipeline(cmdBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_pipeline.get());
    vkCmdBindDescriptorSets(cmdBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_layout.get(), 0, 1, &set, 0, nullptr);
}

void ComputePipeline::pushConstantRaw(VkCommandBuffer cmdBuffer, const void* data, std::uint32_t size) const
{
    chk(size <= m_pushSize, "push constant data is larger than the declared push constant range");
    vkCmdPushConstants(cmdBuffer, m_layout.get(), m_pushStage, 0, size, data);
}

} // namespace yar

