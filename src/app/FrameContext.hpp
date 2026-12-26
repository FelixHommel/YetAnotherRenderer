#pragma once

#include "graphics/Device.hpp"
#include "utility/UniqueHandle.hpp"

#include <vulkan/vulkan_core.h>

/// \brief Helper resource to manage frame cycle.
class FrameContext
{
public:
    explicit FrameContext(const yar::Device& device);

    void waitForGPU() const;

    void begin();
    void end();

    /// \brief Submit the frame to a queue.
    void submit(VkQueue queue, VkPipelineStageFlags waitStage, VkSemaphore signalSemaphore);

    [[nodiscard]] VkCommandBuffer commandBuffer() const noexcept { return m_cmdBuffer; }
    [[nodiscard]] VkSemaphore imageAvailable() const noexcept { return m_imageAvailableSem.get(); }
    [[nodiscard]] VkQueryPool queryPool() const noexcept { return m_queryPool.get(); }

private:
    VkDevice m_device{ VK_NULL_HANDLE };

    yar::UniqueCommandPool m_cmdPool;
    VkCommandBuffer m_cmdBuffer{ VK_NULL_HANDLE };
    yar::UniqueSemaphore m_imageAvailableSem;
    yar::UniqueFence m_inFlight;
    yar::UniqueQueryPool m_queryPool;
};

