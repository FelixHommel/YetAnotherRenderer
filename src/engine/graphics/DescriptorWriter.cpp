#include "DescriptorWriter.hpp"
#include "graphics/Device.hpp"

#include <vulkan/vulkan_core.h>

#include <cstdint>
#include <utility>
#include <variant>
#include <vector>

namespace yar
{

DescriptorWriter& DescriptorWriter::storageImage(std::uint32_t binding, VkImageView view, VkImageLayout layout)
{
    Entry entry{
        .binding = binding,
        .type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
        .info = VkDescriptorImageInfo{ .sampler = VK_NULL_HANDLE, .imageView = view, .imageLayout = layout },
    };

    m_entries.push_back(std::move(entry));

    return *this;
}

DescriptorWriter& DescriptorWriter::storageImage(std::uint32_t binding, VkDescriptorImageInfo imageInfo)
{
    Entry entry{
        .binding = binding,
        .type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
        .info = std::move(imageInfo),
    };

    m_entries.push_back(std::move(entry));

    return *this;
}

DescriptorWriter& DescriptorWriter::uniformBuffer(
    std::uint32_t binding, VkBuffer buffer, VkDeviceSize range, VkDeviceSize offset
)
{
    Entry entry{
        .binding = binding,
        .type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
        .info = VkDescriptorBufferInfo{ .buffer = buffer, .offset = offset, .range = range },
    };

    m_entries.push_back(std::move(entry));

    return *this;
}

DescriptorWriter& DescriptorWriter::uniformBuffer(std::uint32_t binding, VkDescriptorBufferInfo bufferInfo)
{
    Entry entry{
        .binding = binding,
        .type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
        .info = std::move(bufferInfo),
    };

    m_entries.push_back(std::move(entry));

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

