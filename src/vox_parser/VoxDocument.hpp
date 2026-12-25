#pragma once

#include "VoxPalette.hpp"

#include <glm/glm.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace yar::vox
{

constexpr std::size_t BYTES_PER_VOXEL{ 4 };

struct Voxel
{
    std::uint8_t x;
    std::uint8_t y;
    std::uint8_t z;
    std::uint8_t colorIndex;

    bool operator==(const Voxel&) const = default;
};

static_assert(sizeof(Voxel) == BYTES_PER_VOXEL);

struct VoxModel
{
    glm::uvec3 size{ 0 };
    std::vector<Voxel> voxels;
};

struct VoxDocument
{
    std::uint32_t version{ 0 };
    std::vector<VoxModel> models;
    VoxPalette palette{};
};

} // namespace yar::vox

