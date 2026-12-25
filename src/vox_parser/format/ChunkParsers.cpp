#include "ChunkParsers.hpp"
#include "VoxDocument.hpp"
#include "VoxError.hpp"
#include "VoxPalette.hpp"
#include "utility/BinaryReader.hpp"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <format>
#include <span>
#include <vector>

namespace
{

constexpr std::uint32_t MAX_MODEL_EXTENT{ 256 };

} // namespace

namespace yar::vox
{

[[nodiscard]] VoxResult<glm::uvec3> parseSize(std::span<const std::byte> content)
{
    BinaryReader reader{ content };

    const auto x{ reader.read<std::uint32_t>() };
    const auto y{ reader.read<std::uint32_t>() };
    const auto z{ reader.read<std::uint32_t>() };
    if(!x || !y || !z)
        return makeError(VoxError::Cause::Truncated, "SIZEE chunk is too small");

    const auto isValid{ [](std::uint32_t extent) { return extent > 0 && extent <= ::MAX_MODEL_EXTENT; } };
    if(!isValid(*x) || !isValid(*y) || !isValid(*z))
        return makeError(VoxError::Cause::InvalidChunk, std::format("Invalid model size {}x{}x{}", *x, *y, *z));

    return glm::uvec3{ *x, *y, *z };
}

[[nodiscard]] VoxResult<std::vector<Voxel>> parseXyzi(std::span<const std::byte> content)
{
    BinaryReader reader{ content };
    const auto count{ reader.read<std::uint32_t>() };

    if(!count || *count > reader.remaining() / sizeof(Voxel))
        return makeError(VoxError::Cause::Truncated, "XYZI chunk is too small for its voxel count");

    std::vector<Voxel> voxels(*count);
    if(const auto bytes{ reader.readBytes(voxels.size() * sizeof(Voxel)) }; bytes && !bytes->empty())
        std::memcpy(voxels.data(), bytes->data(), bytes->size());

    return voxels;
}

[[nodiscard]] VoxResult<VoxPalette> parseRgba(std::span<const std::byte> content)
{
    BinaryReader reader{ content };
    VoxPalette palette{};

    if(reader.remaining() < palette.size() * sizeof(VoxColor))
        return makeError(VoxError::Cause::Truncated, "RGBA chunk is too small");

    for(std::size_t i{ 1 }; i < palette.size(); ++i)
    {
        const auto r{ reader.read<std::uint8_t>() };
        const auto g{ reader.read<std::uint8_t>() };
        const auto b{ reader.read<std::uint8_t>() };
        const auto a{ reader.read<std::uint8_t>() };

        palette.at(i) = { r.value_or(0), g.value_or(0), b.value_or(0), a.value_or(0) };
    }

    return palette;
}

} // namespace yar::vox

