#pragma once

#include "graphics/Device.hpp"

#include <vulkan/vulkan_core.h>

#include <cstdint>
#include <variant>
#include <vector>

namespace yar
{

/// \brief Collects descriptor writes and applies them to a descriptor set in one \ref vkUpdateDescriptorSets call.
///
/// \note Intended to be used as a temporary object.
///
/// \code
/// DescriptorWriter{}.storageImage(...).uniformBuffer(...).update(...);
/// \endcode
class DescriptorWriter
{
public:
    DescriptorWriter& storageImage(
        std::uint32_t binding, VkImageView view, VkImageLayout layout = VK_IMAGE_LAYOUT_GENERAL
    );
    DescriptorWriter& storageImage(std::uint32_t binding, VkDescriptorImageInfo imageInfo);
    DescriptorWriter& uniformBuffer(
        std::uint32_t binding, VkBuffer buffer, VkDeviceSize range, VkDeviceSize offset = 0
    );
    DescriptorWriter& uniformBuffer(std::uint32_t binding, VkDescriptorBufferInfo bufferInfo);

    void update(const Device& device, VkDescriptorSet set) const;

private:
    struct Entry
    {
        std::uint32_t binding;
        VkDescriptorType type;
        std::variant<VkDescriptorImageInfo, VkDescriptorBufferInfo> info;
    };

    std::vector<Entry> m_entries;
};

} // namespace yar

