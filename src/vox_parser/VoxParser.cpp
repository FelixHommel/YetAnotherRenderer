#include "VoxParser.hpp"
#include "VoxDocument.hpp"
#include "VoxError.hpp"
#include "VoxPalette.hpp"
#include "format/Chunk.hpp"
#include "format/ChunkParsers.hpp"
#include "utility/BinaryReader.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <format>
#include <fstream>
#include <ios>
#include <optional>
#include <span>
#include <system_error>
#include <utility>
#include <vector>

namespace
{

using yar::vox::makeError;
using yar::vox::VoxError;
using yar::vox::VoxResult;

VoxResult<std::vector<std::byte>> readFile(const std::filesystem::path& filepath)
{
    const auto fail{ [&filepath] {
        return makeError(VoxError::Cause::FileAccess, std::format("Could not read file: {}", filepath.string()));
    } };

    std::error_code error;
    const auto size{ std::filesystem::file_size(filepath, error) };
    if(error)
        return fail();

    std::ifstream file{ filepath, std::ios::binary };
    if(!file)
        return fail();

    std::vector<std::byte> buffer(size);
    file.read(reinterpret_cast<char*>(buffer.data()), static_cast<std::streamsize>(size));
    if(!file)
        return fail();

    return buffer;
}

/// \brief Builds up a document chunk by chunk and checks that the chunks fit together.
class DocumentAssembler
{
public:
    explicit DocumentAssembler(std::uint32_t version)
    {
        m_document.version = version;
        m_document.palette = yar::vox::defaultPalette();
    }

    VoxResult<void> add(const yar::vox::Chunk& chunk)
    {
        switch(chunk.id)
        {
            using enum yar::vox::ChunkId;

        case Size:
            return addSize(chunk.content);
        case Xyzi:
            return addVoxels(chunk.content);
        case Rgba:
            return setPalette(chunk.content);
        default:
            return {}; // NOTE: PACK, extensions, and anything else that the parser can't process currently
        }
    }

    VoxResult<yar::vox::VoxDocument> finish() &&
    {
        if(m_pendingSize)
            return makeError(VoxError::Cause::InvalidChunk, "SIZE chunk without a following XYZI chunk");
        if(m_document.models.empty())
            return makeError(VoxError::Cause::NoData, "The file does not contain any model");

        return std::move(m_document);
    }

private:
    yar::vox::VoxDocument m_document;
    std::optional<glm::uvec3> m_pendingSize;

    VoxResult<void> addSize(std::span<const std::byte> content)
    {
        if(m_pendingSize)
            return makeError(VoxError::Cause::InvalidChunk, "Two SIZE chunks in a row");

        const auto size{ yar::vox::parseSize(content) };
        if(!size)
            return std::unexpected{ size.error() };

        m_pendingSize = *size;

        return {};
    }
    VoxResult<void> addVoxels(std::span<const std::byte> content)
    {
        if(!m_pendingSize)
            return makeError(VoxError::Cause::InvalidChunk, "XYZI chunk without a preceding SIZE chunk");

        auto voxels{ yar::vox::parseXyzi(content) };
        if(!voxels)
            return std::unexpected{ std::move(voxels).error() };

        const auto size{ *m_pendingSize };
        for(const auto& voxel : *voxels)
        {
            if(voxel.x >= size.x || voxel.y >= size.y || voxel.z >= size.z || voxel.colorIndex == 0)
                return makeError(VoxError::Cause::InvalidChunk, "Voxel is outside of itsm odel or has color 0");
        }

        m_document.models.emplace_back(size, std::move(*voxels));
        m_pendingSize.reset();

        return {};
    }
    VoxResult<void> setPalette(std::span<const std::byte> content)
    {
        const auto palette{ yar::vox::parseRgba(content) };
        if(!palette)
            return std::unexpected{ palette.error() };

        m_document.palette = *palette;

        return {};
    }
};

} // namespace

namespace yar::vox
{

VoxResult<VoxDocument> parseVoxFromFile(const std::filesystem::path& filepath)
{
    const auto bytes{ ::readFile(filepath) };
    if(!bytes)
        return std::unexpected{ bytes.error() };

    return parseVoxFromBytes(*bytes);
}

VoxResult<VoxDocument> parseVoxFromBytes(std::span<const std::byte> bytes)
{
    BinaryReader file{ bytes };

    if(const auto magic{ file.read<std::uint32_t>() }; magic != fourCC("VOX "))
        return makeError(VoxError::Cause::WrongFormat, "The data does not start with 'VOX '");

    const auto version{ file.read<std::uint32_t>() };
    if(!version)
        return makeError(VoxError::Cause::WrongFormat, "The version number is missing");

    const auto main{ readChunk(file) };
    if(!main)
        return std::unexpected{ main.error() };
    if(main->id != ChunkId::Main)
        return makeError(VoxError::Cause::WrongFormat, "The first chunk is not 'MAIN'");

    ::DocumentAssembler assembler{ *version };
    for(BinaryReader children{ main->children }; !children.empty();)
    {
        const auto chunk{ readChunk(children) };
        if(!chunk)
            return std::unexpected{ chunk.error() };

        if(const auto added{ assembler.add(*chunk) }; !added)
            return std::unexpected{ added.error() };
    }

    return std::move(assembler).finish();
}

} // namespace yar::vox

