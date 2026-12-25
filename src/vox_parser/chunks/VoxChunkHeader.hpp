#pragma once

#include "chunks/VoxChunkId.hpp"

#include <cstdint>

namespace yar::vox
{

struct VoxHeader
{
    ChunkId id;
    std::uint32_t contentBytes;
    std::uint32_t childrenChunksBytes;
};

} // namespace yar::vox

