#include "VoxPalette.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace yar::vox
{

VoxPalette defaultPalette()
{
    // NOTE: Data was extracted from the vox specs at: https://github.com/ephtracy/voxel-model/blob/master/MagicaVoxel-file-format-vox.txt
    constexpr std::array<std::uint8_t, 6> CUBE{ 0xff, 0xcc, 0x99, 0x66, 0x33, 0x00 };
    constexpr std::array<std::uint8_t, 10> RAMP{ 0xee, 0xdd, 0xbb, 0xaa, 0x88, 0x77, 0x55, 0x44, 0x22, 0x11 };
    constexpr std::uint8_t OPAQUE{ 0xff };

    VoxPalette palette{};
    std::size_t index{ 1 };

    for(const auto r : CUBE)
    {
        for(const auto g : CUBE)
        {
            for(const auto b : CUBE)
            {
                if(r != 0 || g != 0 || b != 0)
                    palette.at(index++) = { r, g, b, OPAQUE };
            }
        }
    }

    for(const auto v : RAMP)
        palette.at(index++) = { v, 0, 0, OPAQUE };
    for(const auto v : RAMP)
        palette.at(index++) = { 0, v, 0, OPAQUE };
    for(const auto v : RAMP)
        palette.at(index++) = { 0, 0, v, OPAQUE };
    for(const auto v : RAMP)
        palette.at(index++) = { v, v, v, OPAQUE };

    return palette;
}

} // namespace yar::vox

