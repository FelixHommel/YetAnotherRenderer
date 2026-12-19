#pragma once

#include <glm/glm.hpp>
#include <vulkan/vulkan_core.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace yar::voxels
{

constexpr VkFormat VOXEL_FORMAT{ VK_FORMAT_R8_UINT };

constexpr auto COLORS_PER_PALETTE{ 256uz };
using ColorPalette = std::array<glm::vec4, COLORS_PER_PALETTE>;
constexpr auto PALETTE_BYTES{ static_cast<VkDeviceSize>(sizeof(ColorPalette)) };

struct VoxelGrid
{
    std::uint32_t dimension{ 0 };
    std::vector<std::uint8_t> voxels;

    [[nodiscard]] std::size_t indexOf(std::size_t x, std::size_t y, std::size_t z) const noexcept
    {
        return x + (dimension * (y + (dimension * z)));
    }

    [[nodiscard]] std::uint8_t& at(std::size_t x, std::size_t y, std::size_t z) { return voxels.at(indexOf(x, y, z)); }
};

} // namespace yar::voxels

