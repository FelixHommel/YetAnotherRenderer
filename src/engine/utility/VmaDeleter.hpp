#pragma once

#include <vk_mem_alloc.h>
#include <vulkan/vulkan_core.h>

namespace yar
{

template<auto Destroy>
struct VmaDeleter
{
    VmaAllocator allocator{ VK_NULL_HANDLE };
    VmaAllocation allocation{ VK_NULL_HANDLE };

    template<typename Handle>
    void operator()(Handle handle) const noexcept
    {
        Destroy(allocator, handle, allocation);
    }
};

} // namespace yar

