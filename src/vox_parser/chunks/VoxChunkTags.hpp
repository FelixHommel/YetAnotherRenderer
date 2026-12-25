#pragma once

#include <cstdint>
#include <format>
#include <stdexcept>
#include <string_view>

namespace yar::vox
{

enum class ChunkId : std::uint8_t
{
    MAIN,
    PACK,
    SIZE,
    XYZI,
    RGBA
};

constexpr std::string_view toString(ChunkId name)
{
    switch(name)
    {
        using enum ChunkId;

    case MAIN:
        return "MAIN";
    case PACK:
        return "PACK";
    case SIZE:
        return "SIZE";
    case XYZI:
        return "XYZI";
    case RGBA:
        return "RGBA";
    default:
        return "<unknown>";
    }
}

constexpr ChunkId fromString(std::string_view name)
{
    if(name == toString(ChunkId::MAIN))
        return ChunkId::MAIN;
    if(name == toString(ChunkId::PACK))
        return ChunkId::PACK;
    if(name == toString(ChunkId::SIZE))
        return ChunkId::SIZE;
    if(name == toString(ChunkId::XYZI))
        return ChunkId::XYZI;
    if(name == toString(ChunkId::RGBA))
        return ChunkId::RGBA;

    throw std::runtime_error(std::format("Invalid ChunkTag value: {}", name));
}

} // namespace yar::vox

namespace std
{

template<>
struct formatter<yar::vox::ChunkId> : formatter<string_view>
{
    auto format(yar::vox::ChunkId chunkTag, format_context& ctx) const
    {
        return formatter<string_view>::format(yar::vox::toString(chunkTag), ctx);
    }
};

} // namespace std

