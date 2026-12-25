#pragma once

#include <glm/glm.hpp>

#include <array>
#include <cstddef>
#include <utility>

namespace yar::vox
{

class VoxPalette
{
public:
    static constexpr std::size_t COLORS_PER_PALETTE{ 256uz };
    using PaletteColor_t = glm::u8vec4;
    using Palette_t = std::array<PaletteColor_t, COLORS_PER_PALETTE>;

    VoxPalette() = default;
    VoxPalette(Palette_t&& colors) : m_colors{ std::move(colors) } {}

    [[nodiscard]] const PaletteColor_t& colorAt(std::size_t index) const { return m_colors.at(index + 1); }

private:
    Palette_t m_colors;
};

} // namespace yar::vox

