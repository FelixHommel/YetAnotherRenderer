#pragma once

#include <vulkan/vulkan_core.h>

namespace yar
{

void imageBarrier(
    VkCommandBuffer cmdBuffer,
    VkImage img,
    VkImageLayout oldLayout,
    VkImageLayout newLayout,
    VkPipelineStageFlags srcStage,
    VkAccessFlags srcAccess,
    VkPipelineStageFlags dstStage,
    VkAccessFlags dstAccess
);

} // namespace yar

