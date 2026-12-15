#pragma once

#include "graphics/Device.hpp"
#include "utility/UniqueHandle.hpp"

#include <vulkan/vulkan_core.h>

#include <cstdint>
#include <span>
#include <vector>

namespace yar
{

/// \brief RAII-style wrapper for a \ref VkDescriptorSetLayout object.
///
/// Keeps a copy of its bindings so that matching pool sizes can be derived from it.
class DescriptorSetLayout
{
public:
    DescriptorSetLayout(const Device& device, std::span<const VkDescriptorSetLayoutBinding> bindings);

    [[nodiscard]] VkDescriptorSetLayout handle() const noexcept { return m_layout.get(); }
    [[nodiscard]] std::vector<VkDescriptorPoolSize> poolSizes(std::uint32_t setCount) const;

private:
    using UniqueSetLayout = UniqueHandle<VkDescriptorSetLayout, vkDestroyDescriptorSetLayout>;

    UniqueSetLayout m_layout;
    std::vector<VkDescriptorSetLayoutBinding> m_bindings;
};

} // namespace yar

