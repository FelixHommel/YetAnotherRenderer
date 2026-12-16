#pragma once

#include "utility/VulkanHandleTraits.hpp"

#include <vulkan/vulkan_core.h>

namespace yar
{

/// \brief Auto deleter for vulkan objects.
///
/// Can be used for any deletion function that follows the following calling syntax:
///     vkDestroyObject(VkDevice, VkObject, const VkAllocationCallbacks*);
///
/// \tparam Handle The type of the Vulkan object that is deleted
template<typename Handle>
struct VulkanDeleter
{
    VkDevice device{ VK_NULL_HANDLE };

    void operator()(Handle handle) const noexcept { VulkanHandlerTraits<Handle>::destroy(device, handle, nullptr); }
};

} // namespace yar

