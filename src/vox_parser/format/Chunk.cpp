#include "Chunk.hpp"
#include "VoxError.hpp"
#include "utility/BinaryReader.hpp"

#include <cstdint>
#include <format>
#include <string>
#include <utility>


namespace yar::vox
{

std::string toString(ChunkId id)
{
    constexpr auto CHAR_COUNT{ 4uz };
    constexpr auto BITS_PER_BYTE{ 8uz };
    constexpr auto BITMASK{ 0xffu };

    std::string name;
    for(unsigned int i{ 0 }; i < CHAR_COUNT; ++i)
        name.push_back(static_cast<char>((std::to_underlying(id) >> (BITS_PER_BYTE * i)) & BITMASK));

    return name;
}

VoxResult<Chunk> readChunk(BinaryReader& reader)
{
    const auto id{ reader.read<ChunkId>() };
    const auto contentSize{ reader.read<std::uint32_t>() };
    const auto childrenSize{ reader.read<std::uint32_t>() };

    if(!id || !contentSize || !childrenSize)
        return makeError(VoxError::Cause::Truncated, "Data ends inside of a chunk header");

    const auto content{ reader.readBytes(*contentSize) };
    const auto children{ reader.readBytes(*childrenSize) };

    if(!content || !children)
    {
        return makeError(
            VoxError::Cause::Truncated, std::format("Chunk '{}' is larger than the remaining data", toString(*id))
        );
    }

    return Chunk{ .id = *id, .content = *content, .children = *children };
}

} // namespace yar::vox

