#include "DescriptorPool.hpp"
#include "VulkanCheck.hpp"
#include "graphics/DescriptorSetLayout.hpp"
#include "graphics/Device.hpp"

#include <vulkan/vulkan_core.h>

#include <cstdint>
#include <span>

namespace yar
{

DescriptorPool::DescriptorPool(const Device& device, std::span<const VkDescriptorPoolSize> sizes, std::uint32_t maxSets)
    : m_device{ device.handle() }
{
    VkDescriptorPoolCreateInfo descriptorPoolCI{};
    descriptorPoolCI.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    descriptorPoolCI.maxSets = maxSets;
    descriptorPoolCI.poolSizeCount = static_cast<std::uint32_t>(sizes.size());
    descriptorPoolCI.pPoolSizes = sizes.data();

    VkDescriptorPool pool{ VK_NULL_HANDLE };
    chk(vkCreateDescriptorPool(m_device, &descriptorPoolCI, nullptr, &pool));
    m_pool = UniqueDescriptorPool{ m_device, pool };
}

VkDescriptorSet DescriptorPool::allocate(const DescriptorSetLayout& layout) const
{
    VkDescriptorSetLayout setLayout{ layout.handle() };

    VkDescriptorSetAllocateInfo descriptorSetAI{};
    descriptorSetAI.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    descriptorSetAI.descriptorPool = m_pool.get();
    descriptorSetAI.descriptorSetCount = 1;
    descriptorSetAI.pSetLayouts = &setLayout;

    VkDescriptorSet set{ VK_NULL_HANDLE };
    chk(vkAllocateDescriptorSets(m_device, &descriptorSetAI, &set));

    return set;
}

} // namespace yar

