#pragma once

#include <glm/glm.hpp>

#include <array>
#include <cstddef>

namespace yar::vox
{

constexpr std::size_t PALETTE_SIZE{ 256 };

using VoxColor = glm::u8vec4;
using VoxPalette = std::array<VoxColor, PALETTE_SIZE>;

[[nodiscard]] VoxPalette defaultPalette();

} // namespace yar::vox

