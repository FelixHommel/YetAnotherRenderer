#pragma once

#include <cstdint>
#include <format>
#include <string_view>

namespace yar::vox
{

// NOLINTNEXTLINE(performance-enum-size): Should be a uint32 because that is what is stored in the binary format
enum class VoxVersion : std::uint32_t
{
    VersionUndefined = 0,
    Version10 = 100,
    Version15 = 150,
    Version20 = 200
};

[[nodiscard]] constexpr std::string_view toString(VoxVersion version)
{
    switch(version)
    {
        using enum VoxVersion;

    case Version10:
        return "1.0";
    case Version15:
        return "1.5";
    case Version20:
        return "2.0";
    default:
        return "<unknown>";
    }
}

} // namespace yar::vox

namespace std
{

template<>
struct formatter<yar::vox::VoxVersion> : formatter<string_view>
{
    auto format(yar::vox::VoxVersion version, format_context& ctx) const
    {
        return formatter<string_view>::format(yar::vox::toString(version), ctx);
    }
};

} // namespace std

