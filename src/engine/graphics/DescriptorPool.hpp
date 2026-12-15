#pragma once

#include "graphics/DescriptorSetLayout.hpp"
#include "graphics/Device.hpp"
#include "utility/UniqueHandle.hpp"

#include <cstdint>
#include <vulkan/vulkan_core.h>

#include <span>

namespace yar
{

/// \brief RAII-style wrapper for a \ref VkDescriptorPool object.
///
/// Sets can not be freed individually; they are released together with the pool.
class DescriptorPool
{
public:
    DescriptorPool(const Device& device, std::span<const VkDescriptorPoolSize> sizes, std::uint32_t maxSets);

    [[nodiscard]] VkDescriptorSet allocate(const DescriptorSetLayout& layout) const;

private:
    using UniqueDescriptorPool = UniqueHandle<VkDescriptorPool, vkDestroyDescriptorPool>;

    VkDevice m_device{ VK_NULL_HANDLE };

    UniqueDescriptorPool m_pool;
};

} // namespace yar

