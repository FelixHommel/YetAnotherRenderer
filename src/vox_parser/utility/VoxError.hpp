#pragma once

#include <cstdint>
#include <expected>
#include <string>
#include <utility>

namespace yar::vox
{

struct VoxError
{
    enum class Cause : std::uint8_t
    {
        FileAccess,   ///< The file could not be opened or read.
        WrongFormat,  ///< The data is not a .vox file.
        Truncated,    ///< The data ends before a declared size is reached.
        InvalidChunk, ///< A chunk is complete, but its content makes no sense.
        NoData        ///< There is nothing to load.
    };

    Cause cause;
    std::string message;
};

template<typename T>
using VoxResult = std::expected<T, VoxError>;

[[nodiscard]] inline std::unexpected<VoxError> makeError(VoxError::Cause cause, std::string message)
{
    return std::unexpected<VoxError>{
        { .cause = cause, .message = std::move(message) }
    };
}

} // namespace yar::vox

