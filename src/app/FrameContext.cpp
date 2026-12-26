#include "FrameContext.hpp"
#include "VulkanCheck.hpp"
#include "graphics/Device.hpp"
#include "utility/UniqueHandle.hpp"

#include <vulkan/vulkan_core.h>

#include <cstdint>
#include <limits>

FrameContext::FrameContext(const yar::Device& device) : m_device{ device.handle() }
{
    VkCommandPoolCreateInfo commandPoolCI{};
    commandPoolCI.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    commandPoolCI.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
    commandPoolCI.queueFamilyIndex = device.queueFamily();

    VkCommandPool pool{ VK_NULL_HANDLE };
    yar::chk(vkCreateCommandPool(m_device, &commandPoolCI, nullptr, &pool));
    m_cmdPool = yar::UniqueCommandPool{ m_device, pool };

    VkCommandBufferAllocateInfo cmdBufferAI{};
    cmdBufferAI.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    cmdBufferAI.commandPool = m_cmdPool.get();
    cmdBufferAI.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cmdBufferAI.commandBufferCount = 1;
    yar::chk(vkAllocateCommandBuffers(m_device, &cmdBufferAI, &m_cmdBuffer));

    VkSemaphoreCreateInfo semaphoreCI{};
    semaphoreCI.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

    VkSemaphore semaphore{ VK_NULL_HANDLE };
    yar::chk(vkCreateSemaphore(m_device, &semaphoreCI, nullptr, &semaphore));
    m_imageAvailableSem = yar::UniqueSemaphore{ m_device, semaphore };

    VkFenceCreateInfo fenceCI{};
    fenceCI.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fenceCI.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    VkFence fence{ VK_NULL_HANDLE };
    yar::chk(vkCreateFence(m_device, &fenceCI, nullptr, &fence));
    m_inFlight = yar::UniqueFence{ m_device, fence };

    VkQueryPoolCreateInfo queryPoolCI{};
    queryPoolCI.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO;
    queryPoolCI.queryType = VK_QUERY_TYPE_TIMESTAMP;
    queryPoolCI.queryCount = 2;

    VkQueryPool queryPool{ VK_NULL_HANDLE };
    yar::chk(vkCreateQueryPool(m_device, &queryPoolCI, nullptr, &queryPool));
    m_queryPool = yar::UniqueQueryPool{ m_device, queryPool };
}

void FrameContext::waitForGPU() const
{
    VkFence fence{ m_inFlight.get() };
    yar::chk(vkWaitForFences(m_device, 1, &fence, VK_TRUE, std::numeric_limits<std::uint64_t>::max()));
}

void FrameContext::begin()
{
    yar::chk(vkResetCommandPool(m_device, m_cmdPool.get(), 0));

    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    yar::chk(vkBeginCommandBuffer(m_cmdBuffer, &beginInfo));
}

void FrameContext::end()
{
    yar::chk(vkEndCommandBuffer(m_cmdBuffer));
}

void FrameContext::submit(VkQueue queue, VkPipelineStageFlags waitStage, VkSemaphore signalSemaphore)
{
    VkFence fence{ m_inFlight.get() };
    VkSemaphore waitSemaphore{ m_imageAvailableSem.get() };

    yar::chk(vkResetFences(m_device, 1, &fence));

    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.waitSemaphoreCount = 1;
    submitInfo.pWaitSemaphores = &waitSemaphore;
    submitInfo.pWaitDstStageMask = &waitStage;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &m_cmdBuffer;
    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pSignalSemaphores = &signalSemaphore;
    yar::chk(vkQueueSubmit(queue, 1, &submitInfo, fence));
}

