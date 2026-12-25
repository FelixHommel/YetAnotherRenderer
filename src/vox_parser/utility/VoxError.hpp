#pragma once

#include <cstdint>
#include <string>

namespace yar::vox
{

struct VoxError
{
    enum class Cause : std::uint8_t
    {
        InvalidFile,
        NoData,
        WrongFormat,
        UnexpectedChunk
    };

    Cause cause;
    std::string message;
};

} // namespace yar::vox

