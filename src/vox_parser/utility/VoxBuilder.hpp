#pragma once

#include "components/VoxModel.hpp"

#include <glm/glm.hpp>

#include <optional>
#include <vector>

namespace yar::vox
{

class VoxBuilder
{
public:
    VoxBuilder() = default;

    VoxBuilder& setDimensions(const glm::uvec3& dimensions);
    VoxBuilder& addVoxels(std::vector<glm::u8vec4>&& voxels);

    bool isReady();
    VoxModel build();

    void reset();

private:
    std::optional<glm::uvec3> m_dimensions{ 0 };
    std::optional<std::vector<glm::u8vec4>> m_voxels;
};

} // namespace yar::vox

