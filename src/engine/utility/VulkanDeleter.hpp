#pragma once

#include <vulkan/vulkan_core.h>

namespace yar
{

/// \brief Auto deleter for vulkan objects.
///
/// Can be used for any deletion function that follows the following calling syntax:
///     vkDestroyObject(VkDevice, VkObject, const VkAllocationCallbacks*);
///
/// \tparam Destroy The exact Vulkan function that is called on destruction
template<auto Destroy>
struct VulkanDeleter
{
    VkDevice device{ VK_NULL_HANDLE };

    template<typename Handle>
    void operator()(Handle handle) const noexcept
    {
        Destroy(device, handle, nullptr);
    }
};

} // namespace yar

