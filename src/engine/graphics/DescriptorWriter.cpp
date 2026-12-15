#include "DescriptorWriter.hpp"
#include "graphics/Device.hpp"

#include <utility>
#include <variant>
#include <vector>
#include <vulkan/vulkan_core.h>

#include <cstdint>

namespace yar
{

DescriptorWriter& DescriptorWriter::storageImage(std::uint32_t binding, VkImageView view, VkImageLayout layout)
{
    m_entries.emplace_back(
        binding,
        VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
        VkDescriptorImageInfo{ .sampler = VK_NULL_HANDLE, .imageView = view, .imageLayout = layout }
    );

    return *this;
}

DescriptorWriter& DescriptorWriter::uniformBuffer(
    std::uint32_t binding, VkBuffer buffer, VkDeviceSize range, VkDeviceSize offset
)
{
    m_entries.emplace_back(
        binding,
        VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
        VkDescriptorBufferInfo{ .buffer = buffer, .offset = offset, .range = range }
    );

    return *this;
}

void DescriptorWriter::update(const Device& device, VkDescriptorSet set) const
{
    std::vector<VkWriteDescriptorSet> writes;
    writes.reserve(m_entries.size());

    for(const auto& entry : m_entries)
    {
        VkWriteDescriptorSet write{};
        write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        write.dstSet = set;
        write.dstBinding = entry.binding;
        write.descriptorCount = 1;
        write.descriptorType = entry.type;

        if(const auto* image{ std::get_if<VkDescriptorImageInfo>(&entry.info) })
            write.pImageInfo = image;
        else if(const auto* buffer{ std::get_if<VkDescriptorBufferInfo>(&entry.info) })
            write.pBufferInfo = buffer;

        writes.push_back(std::move(write));
    }

    vkUpdateDescriptorSets(device.handle(), static_cast<std::uint32_t>(writes.size()), writes.data(), 0, nullptr);
}

} // namespace yar

