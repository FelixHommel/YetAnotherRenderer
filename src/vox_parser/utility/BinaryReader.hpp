#pragma once

#include <cstddef>
#include <cstring>
#include <span>
#include <string>
#include <type_traits>

namespace yar::vox
{

class BinaryReader
{
public:
    BinaryReader(std::span<const std::byte> data) : m_data{ data } {}

    [[nodiscard]] bool empty() const noexcept { return m_data.empty(); }

    /// \brief Read and take exactly sizeof(T) bytes.
    template<typename T>
        requires std::is_trivially_constructible_v<T>
    T take()
    {
        const auto bytes{ readBytes(sizeof(T)) };

        T value;
        std::memcpy(&value, bytes.data(), sizeof(T));

        return value;
    }

    /// \brief Read and take exactly \p numBytes bytes and store them in a \p T type.
    template<typename T>
    T take(std::size_t numBytes);

    template<>
    std::string take(std::size_t numBytes)
    {
        const auto bytes{ readBytes(numBytes) };

        return { reinterpret_cast<const char*>(bytes.data()), bytes.size() };
    }

    void forwardBy(std::size_t numBytes);

private:
    std::span<const std::byte> m_data;

    std::span<const std::byte> readBytes(std::size_t numBytes);
};

} // namespace yar::vox

