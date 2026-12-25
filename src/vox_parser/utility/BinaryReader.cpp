#include "BinaryReader.hpp"

#include <cstddef>
#include <optional>
#include <span>

namespace yar::vox
{

std::optional<std::span<const std::byte>> BinaryReader::readBytes(std::size_t numBytes) noexcept
{
    if(numBytes > m_data.size())
        return std::nullopt;

    const auto result{ m_data.first(numBytes) };
    m_data = m_data.subspan(numBytes);

    return result;
}

} // namespace yar::vox

