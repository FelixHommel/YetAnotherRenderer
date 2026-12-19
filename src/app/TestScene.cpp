#include "TestScene.hpp"
#include "voxels/VoxelDefinitions.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

yar::voxels::VoxelGrid makeTestGrid()
{
    constexpr std::uint32_t DIMENSION{ 128 };

    yar::voxels::VoxelGrid grid{
        .dimension = DIMENSION,
        .voxels = std::vector<std::uint8_t>(
            static_cast<std::size_t>(DIMENSION) * static_cast<std::size_t>(DIMENSION)
                * static_cast<std::size_t>(DIMENSION),
            0
        ),
    };

    // NOLINTBEGIN(readability-magic-numbers): For the purpose of generating a color palette magic numbers are fine.
    for(std::size_t z{ 0 }; z < DIMENSION; ++z)
    {
        for(std::size_t y{ 0 }; y < DIMENSION; ++y)
        {
            for(std::size_t x{ 0 }; x < DIMENSION; ++x)
            {
                // Make a checkered ground
                if(y < 8)
                    grid.at(x, y, z) = ((((x / 8) + (z / 8)) & 1) != 0u) ? 1 : 2;

                const float dx{ static_cast<float>(x) - 64.f };
                const float dy{ static_cast<float>(y) - 64.f };
                const float dz{ static_cast<float>(z) - 64.f };

                // Make a sphere
                if((dx * dx) + (dy * dy) + (dz * dz) < (24.f * 24.f))
                    grid.at(x, y, z) = 3;

                // Make a pillar
                if(x > 100 && x < 110 && z > 20 && z < 30 && y < 50)
                    grid.at(x, y, z) = 4;
            }
        }
    }
    // NOLINTEND(readability-magic-numbers)

    return grid;
}

yar::voxels::ColorPalette makeTestPalette()
{
    yar::voxels::ColorPalette palette;

    // NOLINTBEGIN(readability-magic-numbers): For the purpose of generating a color palette magic numbers are fine.
    palette.fill(glm::vec4(0.5f, 0.5f, 0.5f, 1.f));
    palette.at(1) = glm::vec4(0.3f, 0.3f, 0.32f, 1.f);
    palette.at(2) = glm::vec4(0.45f, 0.45f, 0.48f, 1.f);
    palette.at(3) = glm::vec4(0.85f, 0.2f, 0.15f, 1.f);
    palette.at(4) = glm::vec4(0.9f, 0.75f, 0.2f, 1.f);
    // NOLINTEND(readability-magic-numbers)

    return palette;
}

