#pragma once

#include "components/VoxModel.hpp"
#include "components/VoxPalette.hpp"
#include "components/VoxVersion.hpp"

#include <format>
#include <span>
#include <utility>
#include <vector>

namespace yar::vox
{

class VoxDocument
{
public:
    VoxDocument(VoxVersion version, std::vector<VoxModel> models, VoxPalette palette)
        : m_version{ version }, m_models{ std::move(models) }, m_palette{ std::move(palette) }
    {}

    [[nodiscard]] VoxVersion version() const noexcept { return m_version; }
    [[nodiscard]] std::span<const VoxModel> models() const noexcept { return m_models; }
    [[nodiscard]] const VoxPalette& palette() const noexcept { return m_palette; }

private:
    VoxVersion m_version;
    std::vector<VoxModel> m_models;
    VoxPalette m_palette;
};

} // namespace yar::vox

namespace std
{

template<>
struct formatter<yar::vox::VoxDocument>
{
    static constexpr auto parse(format_parse_context& ctx) { return ctx.begin(); }

    auto format(const yar::vox::VoxDocument& model, auto& ctx) const
    {
        return format_to(ctx.out(), "{{\n\tversion: {}\n\tmodels: {}\n}}", model.version(), model.models());
    }
};

} // namespace std

