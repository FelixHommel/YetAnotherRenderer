#include "VoxParser.hpp"
#include "chunks/VoxChunkHeader.hpp"
#include "chunks/VoxChunkId.hpp"
#include "components/VoxDocument.hpp"
#include "components/VoxModel.hpp"
#include "components/VoxPalette.hpp"
#include "components/VoxVersion.hpp"
#include "utility/BinaryReader.hpp"
#include "utility/VoxBuilder.hpp"
#include "utility/VoxError.hpp"

#include <glm/glm.hpp>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <expected>
#include <filesystem>
#include <format>
#include <fstream>
#include <ios>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace
{

constexpr auto MAGIC_BYTES{ 4uz };
constexpr auto CHUNK_ID_BYTES{ 4uz };

constexpr auto MAGIC_VALUE{ "VOX " };

std::vector<std::byte> readFileToBytes(const std::filesystem::path& filepath)
{
    std::ifstream file{ filepath, std::ios::binary | std::ios::ate };
    file.unsetf(std::ios::skipws);

    const auto size{ file.tellg() };
    std::vector<std::byte> buffer(static_cast<std::size_t>(size));

    file.seekg(0, std::ios::beg);
    file.read(reinterpret_cast<char*>(buffer.data()), size);

    return buffer;
}

yar::vox::VoxHeader readChunkHeader(yar::vox::BinaryReader& reader)
{
    const yar::vox::ChunkId chunkId{ yar::vox::fromString(reader.take<std::string>(CHUNK_ID_BYTES)) };
    const auto contentBytes{ reader.take<std::uint32_t>() };
    const auto childrenBytes{ reader.take<std::uint32_t>() };

    return { .id = chunkId, .contentBytes = contentBytes, .childrenChunksBytes = childrenBytes };
}

std::uint32_t parsePackChunk(yar::vox::BinaryReader& reader)
{
    return reader.take<std::uint32_t>();
}

glm::uvec3 parseSizeChunk(yar::vox::BinaryReader& reader)
{
    const auto x{ reader.take<std::uint32_t>() };
    const auto y{ reader.take<std::uint32_t>() };
    const auto z{ reader.take<std::uint32_t>() };

    return { x, y, z };
}

std::vector<glm::u8vec4> parseXyziChunk(yar::vox::BinaryReader& reader)
{
    // NOLINTNEXTLINE(readability-identifier-naming): this is in line with the vox spec
    const auto N{ reader.take<std::uint32_t>() };

    std::vector<glm::u8vec4> voxels;
    voxels.reserve(static_cast<std::size_t>(N));

    for(auto it{ 0u }; it < N; ++it)
    {
        const auto x{ reader.take<std::uint8_t>() };
        const auto y{ reader.take<std::uint8_t>() };
        const auto z{ reader.take<std::uint8_t>() };
        const auto i{ reader.take<std::uint8_t>() };

        voxels.emplace_back(x, y, z, i);
    }

    return voxels;
}

yar::vox::VoxPalette parseRgbaChunk(yar::vox::BinaryReader& reader)
{
    yar::vox::VoxPalette::Palette_t tempPalatte;
    for(std::size_t i{ 0 }; i < yar::vox::VoxPalette::COLORS_PER_PALETTE; ++i)
    {
        const auto r{ reader.take<std::uint8_t>() };
        const auto g{ reader.take<std::uint8_t>() };
        const auto b{ reader.take<std::uint8_t>() };
        const auto a{ reader.take<std::uint8_t>() };

        tempPalatte.at(i) = { r, g, b, a };
    }

    return { std::move(tempPalatte) };
}

} // namespace

namespace yar::vox
{

std::expected<VoxDocument, VoxError> parseVoxFromFile(const std::filesystem::path& filepath)
{
    if(!std::filesystem::exists(filepath) || std::filesystem::is_directory(filepath) || filepath.extension() != ".vox")
    {
        return std::unexpected<VoxError>({
            .cause = VoxError::Cause::InvalidFile,
            .message = std::format("The provided file is not a '.vox' file: {}", filepath.string()),
        });
    }

    return parseVoxFromBytes(::readFileToBytes(filepath));
}

std::expected<VoxDocument, VoxError> parseVoxFromBytes(std::span<const std::byte> bytes)
{
    if(bytes.empty())
    {
        return std::unexpected<VoxError>({
            .cause = VoxError::Cause::NoData,
            .message = "The provided data is empty",
        });
    }

    BinaryReader reader{ bytes };

    if(const auto magic{ reader.take<std::string>(::MAGIC_BYTES) }; magic != ::MAGIC_VALUE)
    {
        return std::unexpected<VoxError>({
            .cause = VoxError::Cause::WrongFormat,
            .message = std::format("The file does not start with the magic '{}' string", ::MAGIC_VALUE),
        });
    }

    const auto version{ reader.take<VoxVersion>() };

    if(const VoxHeader header{ ::readChunkHeader(reader) }; header.id != ChunkId::MAIN)
    {
        return std::unexpected<VoxError>({
            .cause = VoxError::Cause::WrongFormat,
            .message = std::format("Expected the first chunk to be '{}', instead got '{}'", ChunkId::MAIN, header.id),
        });
    }

    VoxBuilder builder{};

    std::vector<VoxModel> models;
    VoxPalette palette{};
    while(!reader.empty())
    {
        switch(const VoxHeader header{ ::readChunkHeader(reader) }; header.id)
        {
            using enum ChunkId;

        case PACK:
            models.reserve(::parsePackChunk(reader));
            break;
        case SIZE:
            builder.setDimensions(::parseSizeChunk(reader));
            break;
        case XYZI:
            builder.addVoxels(::parseXyziChunk(reader));
            break;
        case RGBA:
            palette = ::parseRgbaChunk(reader);
            break;
        default:
            return std::unexpected<VoxError>({
                .cause = VoxError::Cause::UnexpectedChunk,
                .message = std::format("Encountered unexpected chunk: {}", header.id),
            });
        }

        if(builder.isReady())
        {
            models.emplace_back(builder.build());
            builder.reset();
        }
    }

    if(builder.isReady())
        models.emplace_back(builder.build());

    return VoxDocument{ version, models, palette };
}

} // namespace yar::vox

