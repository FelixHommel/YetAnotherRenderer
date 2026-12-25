#pragma once

#include <glm/glm.hpp>

#include <format>
#include <span>
#include <vector>

namespace yar::vox
{

class VoxModel
{
public:
    static constexpr auto COMPONENTS_PER_VOXEL{ 4uz };

    VoxModel(const glm::uvec3& dimensions, const std::vector<glm::u8vec4>& voxels)
        : m_dimensions{ dimensions }, m_voxels{ voxels }
    {}

    [[nodiscard]] const glm::uvec3& dimensions() const noexcept { return m_dimensions; }
    [[nodiscard]] std::span<const glm::u8vec4> voxels() const noexcept { return m_voxels; }

private:
    glm::uvec3 m_dimensions{ 0 };
    std::vector<glm::u8vec4> m_voxels;
};

} // namespace yar::vox

namespace std
{

template<>
struct formatter<glm::uvec3> : formatter<glm::uint>
{
    auto format(const glm::uvec3& v, auto& ctx) const
    {
        auto out = ctx.out();
        *out++ = '(';

        for(int i = 0; i < glm::uvec3::length(); ++i)
        {
            if(i != 0)
                out = std::ranges::copy(std::string_view{ ", " }, out).out;

            ctx.advance_to(out);
            out = formatter<glm::uint>::format(v[i], ctx);
        }

        *out++ = ')';
        return out;
    }
};

template<>
struct formatter<glm::u8vec4> : formatter<glm::uint>
{
    auto format(const glm::u8vec4& v, auto& ctx) const
    {
        auto out = ctx.out();
        *out++ = '(';

        for(int i = 0; i < glm::uvec4::length(); ++i)
        {
            if(i != 0)
                out = std::ranges::copy(std::string_view{ ", " }, out).out;

            ctx.advance_to(out);
            out = formatter<glm::uint>::format(v[i], ctx);
        }

        *out++ = ')';
        return out;
    }
};

template<>
struct formatter<yar::vox::VoxModel>
{
    static constexpr auto parse(format_parse_context& ctx) { return ctx.begin(); }

    auto format(const yar::vox::VoxModel& model, auto& ctx) const
    {
        return format_to(ctx.out(), "\n\t\tdimensions: {}\n\t\tvoxels: {}\n\t", model.dimensions(), model.voxels());
    }
};

} // namespace std
