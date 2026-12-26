#pragma once

#include "VoxDocument.hpp"
#include "VoxError.hpp"

#include <cstddef>
#include <filesystem>
#include <span>

namespace yar::vox
{

[[nodiscard]] VoxResult<VoxDocument> parseVoxFromFile(const std::filesystem::path& filepath);
[[nodiscard]] VoxResult<VoxDocument> parseVoxFromBytes(std::span<const std::byte> bytes);

} // namespace yar::vox

