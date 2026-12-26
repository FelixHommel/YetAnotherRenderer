#include "VoxDocument.hpp"
#include "VoxError.hpp"
#include "VoxPalette.hpp"
#include "VoxParser.hpp"
#include "format/ChunkParsers.hpp"

#include <catch2/catch_test_macros.hpp>

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

namespace
{

using yar::vox::VoxError;
using Bytes = std::vector<std::byte>;

void append(Bytes& out, const Bytes& tail)
{
    out.insert(out.end(), tail.begin(), tail.end());
}

Bytes u32(std::uint32_t value)
{
    constexpr auto SUFFIX{ 0xffu };
    constexpr auto BYTES_IN_UINT_32{ 4 };
    constexpr auto BITHSHIFT_AMOUNT{ 8 };

    Bytes out;
    for(unsigned int i{ 0 }; i < BYTES_IN_UINT_32; ++i)
        out.push_back(static_cast<std::byte>((value >> (BITHSHIFT_AMOUNT * i)) & SUFFIX));

    return out;
}

Bytes text(std::string_view value)
{
    Bytes out;
    for(const auto& c : value)
        out.push_back(static_cast<std::byte>(c));

    return out;
}

Bytes chunk(std::string_view id, const Bytes& content, const Bytes& children = {})
{
    Bytes out{ text(id) };
    append(out, u32(static_cast<std::uint32_t>(content.size())));
    append(out, u32(static_cast<std::uint32_t>(children.size())));
    append(out, content);
    append(out, children);

    return out;
}

Bytes sizeChunk(std::uint32_t x, std::uint32_t y, std::uint32_t z)
{
    Bytes content{ u32(x) };
    append(content, u32(y));
    append(content, u32(z));

    return chunk("SIZE", content);
}

Bytes xyziChunk(const std::vector<yar::vox::Voxel>& voxels)
{
    Bytes content{ u32(static_cast<std::uint32_t>(voxels.size())) };
    for(const auto& v : voxels)
    {
        for(const auto& component : { v.x, v.y, v.z, v.colorIndex })
            content.push_back(static_cast<std::byte>(component));
    }

    return chunk("XYZI", content);
}

Bytes file(const std::vector<Bytes>& chunks)
{
    constexpr std::uint32_t VERSION{ 150 };

    Bytes children;
    for(const auto& c : chunks)
        append(children, c);

    Bytes out{ text("VOX ") };
    append(out, u32(VERSION));
    append(out, chunk("MAIN", {}, children));

    return out;
}

VoxError::Cause causeOf(const Bytes& data)
{
    const auto result{ yar::vox::parseVoxFromBytes(data) };
    REQUIRE_FALSE(result.has_value());

    return result.error().cause;
}

// clang-format off
// NOLINTNEXTLINE(*-identifier-naming): This is essentially a global constant
const Bytes MINMIAL{ file({ sizeChunk(2, 2, 2), xyziChunk({ { .x = 1, .y = 0, .z = 1, .colorIndex = 7 } }) }) };
// clang-format on

} // namespace

namespace yar::vox::testing
{

TEST_CASE("VoxParser", "[unit][vox]")
{
    SECTION("A minimal file is parsed")
    {
        const auto& document{ yar::vox::parseVoxFromBytes(MINMIAL) };

        REQUIRE(document.has_value());
        CHECK(document->version == 150);
        REQUIRE(document->models.size() == 1);
        CHECK(document->models.front().size == glm::uvec3{ 2, 2, 2 });
        // clang-format off
        CHECK(document->models.front().voxels == std::vector<yar::vox::Voxel>{ { 1, 0, 1, 7 } });
        // clang-format on
        CHECK(document->palette == yar::vox::defaultPalette());
    }

    SECTION("The palette of the file is shifted by one")
    {
        constexpr auto PALETTE_SIZE{ 1024uz };
        constexpr auto COLOR_2_OFFSET{ 8 };
        constexpr std::byte COLOR_1{ 10 };
        constexpr std::byte COLOR_2{ 20 };

        Bytes colors(PALETTE_SIZE, std::byte{ 0 });
        colors[0] = COLOR_1;
        colors[PALETTE_SIZE - COLOR_2_OFFSET] = COLOR_2;

        const auto palette{ yar::vox::parseRgba(colors) };

        REQUIRE(palette.has_value());
        CHECK(palette->at(0).r == 0);
        CHECK(palette->at(1).r == 10);
        CHECK(palette->at(255).r == 20);
    }

    SECTION("The default palette matches the specification")
    {
        const auto palette{ yar::vox::defaultPalette() };

        CHECK(palette[0] == VoxColor{ 0, 0, 0, 0 });
        CHECK(palette[1] == VoxColor{ 255, 255, 255, 255 });
        CHECK(palette[2] == VoxColor{ 255, 255, 204, 255 }); // 0xffccffff
        CHECK(palette[215] == VoxColor{ 0, 0, 51, 255 });    // 0xff330000
        CHECK(palette[216] == VoxColor{ 238, 0, 0, 255 });   // 0xff0000ee
        CHECK(palette[255] == VoxColor{ 17, 17, 17, 255 });  // 0xff111111
    }

    SECTION("Every truncation of a valid file is an error")
    {
        for(std::size_t length{ 0 }; length < MINMIAL.size(); ++length)
        {
            const Bytes truncated(MINMIAL.begin(), MINMIAL.begin() + static_cast<std::ptrdiff_t>(length));
            CHECK_FALSE(yar::vox::parseVoxFromBytes(truncated).has_value());
        }
    }

    SECTION("Invalid data is rejected")
    {
        using enum VoxError::Cause;

        CHECK(causeOf(text("PNG nonsense")) == WrongFormat);
        CHECK(causeOf(file({})) == NoData);
        CHECK(causeOf(file({ xyziChunk({}) })) == InvalidChunk);
        CHECK(causeOf(file({ sizeChunk(1, 1, 1) })) == InvalidChunk);
        CHECK(causeOf(file({ sizeChunk(0, 1, 1), xyziChunk({}) })) == InvalidChunk);
        // clang-format off
        CHECK(causeOf(file({ sizeChunk(1, 1, 1), xyziChunk({ { 1, 0, 0, 1 } }) })) == InvalidChunk);
        // clang-format on
        CHECK(causeOf(file({ sizeChunk(1, 1, 1), chunk("XYZI", u32(0xffffffffu)) })) == Truncated);
    }

    SECTION("A missing file is reported")
    {
        const auto result{ yar::vox::parseVoxFromFile("does/not/exist.vox") };

        REQUIRE_FALSE(result.has_value());
        CHECK(result.error().cause == VoxError::Cause::FileAccess);
    }
}

} // namespace yar::vox::testing

