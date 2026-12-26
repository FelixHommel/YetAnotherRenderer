#pragma once

#include <bit>
#include <cstddef>
#include <cstring>
#include <optional>
#include <span>
#include <type_traits>

namespace yar::vox
{

static_assert(std::endian::native == std::endian::little, "The .vox parser assumes a little-endian host");

/// \brief Non-owning and bounds checked cursor over a byte buffer.
class BinaryReader
{
public:
    explicit BinaryReader(std::span<const std::byte> data) : m_data{ data } {}

    [[nodiscard]] bool empty() const noexcept { return m_data.empty(); }
    [[nodiscard]] std::size_t remaining() const noexcept { return m_data.size(); }

    [[nodiscard]] std::optional<std::span<const std::byte>> readBytes(std::size_t numBytes) noexcept;

    template<typename T>
        requires std::is_trivially_constructible_v<T>
    [[nodiscard]] std::optional<T> read()
    {
        const auto bytes{ readBytes(sizeof(T)) };
        if(!bytes)
            return std::nullopt;

        T value{};
        std::memcpy(&value, bytes->data(), sizeof(T));

        return value;
    }

private:
    std::span<const std::byte> m_data;
};

} // namespace yar::vox

