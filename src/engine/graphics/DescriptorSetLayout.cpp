#include "DescriptorSetLayout.hpp"
#include "VulkanCheck.hpp"
#include "graphics/Device.hpp"

#include <vulkan/vulkan_core.h>

#include <algorithm>
#include <cstdint>
#include <span>
#include <vector>

namespace yar
{

DescriptorSetLayout::DescriptorSetLayout(const Device& device, std::span<const VkDescriptorSetLayoutBinding> bindings)
    : m_bindings{ bindings.cbegin(), bindings.cend() }
{
    VkDescriptorSetLayoutCreateInfo layoutCI{};
    layoutCI.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layoutCI.bindingCount = static_cast<std::uint32_t>(m_bindings.size());
    layoutCI.pBindings = m_bindings.data();

    VkDescriptorSetLayout layout{ VK_NULL_HANDLE };
    chk(vkCreateDescriptorSetLayout(device.handle(), &layoutCI, nullptr, &layout));
    m_layout = UniqueSetLayout{ layout, device.handle() };
}

std::vector<VkDescriptorPoolSize> DescriptorSetLayout::poolSizes(std::uint32_t setCount) const
{
    std::vector<VkDescriptorPoolSize> sizes;

    for(const auto& binding : m_bindings)
    {
        const std::uint32_t count{ binding.descriptorCount * setCount };

        if(const auto it{ std::ranges::find(sizes, binding.descriptorType, &VkDescriptorPoolSize::type) };
           it != sizes.cend())
        {
            it->descriptorCount += count;
        }
        else
            sizes.push_back({ .type = binding.descriptorType, .descriptorCount = count });
    }

    return sizes;
}

} // namespace yar

