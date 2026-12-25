#include "VoxBuilder.hpp"
#include "components/VoxModel.hpp"

#include <stdexcept>
#include <utility>
#include <vector>

namespace yar::vox
{

VoxBuilder& VoxBuilder::setDimensions(const glm::uvec3& dimensions)
{
    m_dimensions = dimensions;

    return *this;
}

VoxBuilder& VoxBuilder::addVoxels(std::vector<glm::u8vec4>&& voxels)
{
    m_voxels = std::move(voxels);

    return *this;
}

bool VoxBuilder::isReady()
{
    return m_dimensions.has_value() && m_voxels.has_value();
}

VoxModel VoxBuilder::build()
{
    if(!isReady())
        throw std::runtime_error("Builder is not ready to produce a VoxModel");

    // NOLINTNEXTLINE(bugprone-unchecked-optional-access): is checked with isReady()
    return { *m_dimensions, std::move(*m_voxels) };
}

void VoxBuilder::reset()
{
    m_dimensions.reset();
    m_voxels.reset();
}

} // namespace yar::vox

