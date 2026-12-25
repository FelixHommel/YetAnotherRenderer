#include "VoxParser.hpp"

#include "catch2/catch_test_macros.hpp"

#include <filesystem>
#include <print>

namespace yar::testing::vox
{

TEST_CASE("VoxParser", "[unit][vox]")
{
    const auto model{ yar::vox::parseVoxFromFile(YAR_ROOT / std::filesystem::path("demo.vox")) };

    CHECK(model.has_value());

    std::println("Voxel document:\n{}", model.value());
}

} // namespace yar::testing::vox

