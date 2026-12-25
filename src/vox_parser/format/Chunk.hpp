#pragma once

#include "VoxError.hpp"
#include "utility/BinaryReader.hpp"

#include <cstdint>
#include <span>
#include <string>

namespace yar::vox
{

/// \brief Pack four characters into the integer which results from reading them from a file.
[[nodiscard]] constexpr std::uint32_t fourCC(const char (&id)[5]) noexcept // NOLINT(*-avoid-c-arrays,*-magic-numbers)
{
    constexpr auto CHAR_COUNT{ 4uz };
    constexpr auto BITS_PER_BYTE{ 8uz };

    std::uint32_t result{ 0 };
    for(unsigned int i{ 0 }; i < CHAR_COUNT; ++i)
    {
        const auto character{ static_cast<std::uint8_t>(id[i]) };
        result |= static_cast<std::uint32_t>(character) << (BITS_PER_BYTE * i);
    }

    return result;
}

/// \brief The chunks the parser understands. Any other chunk is treated as valid but gets skipped.
enum class ChunkId : std::uint32_t
{
    Main = fourCC("MAIN"),
    Size = fourCC("SIZE"),
    Xyzi = fourCC("XYZI"),
    Rgba = fourCC("RGBA")
};

/// \brief A view of one chunk inside of the file buffer.
struct Chunk
{
    ChunkId id;
    std::span<const std::byte> content;
    std::span<const std::byte> children;
};

[[nodiscard]] std::string toString(ChunkId id);

[[nodiscard]] VoxResult<Chunk> readChunk(BinaryReader& reader);

} // namespace yar::vox

