#include "BinaryReader.hpp"

#include <cstddef>
#include <span>

namespace yar::vox
{

void BinaryReader::forwardBy(std::size_t numBytes)
{
    m_data = m_data.subspan(numBytes);
}

std::span<const std::byte> BinaryReader::readBytes(std::size_t numBytes)
{
    // TODO: bounds check

    const auto result{ m_data.first(numBytes) };
    m_data = m_data.subspan(numBytes);

    return result;
}

} // namespace yar::vox

