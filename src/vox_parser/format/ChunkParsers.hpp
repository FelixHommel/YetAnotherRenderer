#pragma once

#include "VoxDocument.hpp"
#include "VoxError.hpp"
#include "VoxPalette.hpp"

#include <glm/glm.hpp>

#include <cstddef>
#include <span>
#include <vector>

namespace yar::vox
{

[[nodiscard]] VoxResult<glm::uvec3> parseSize(std::span<const std::byte> content);
[[nodiscard]] VoxResult<std::vector<Voxel>> parseXyzi(std::span<const std::byte> content);
[[nodiscard]] VoxResult<VoxPalette> parseRgba(std::span<const std::byte> content);

} // namespace yar::vox

