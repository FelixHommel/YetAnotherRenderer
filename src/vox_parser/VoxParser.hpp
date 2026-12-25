#pragma once

#include "components/VoxDocument.hpp"
#include "utility/VoxError.hpp"

#include <cstddef>
#include <expected>
#include <filesystem>
#include <span>

namespace yar::vox
{

std::expected<VoxDocument, VoxError> parseVoxFromFile(const std::filesystem::path& filepath);
std::expected<VoxDocument, VoxError> parseVoxFromBytes(std::span<const std::byte> bytes);

} // namespace yar::vox

