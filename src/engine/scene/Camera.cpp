#include "Camera.hpp"

#include <algorithm>
#include <cmath>

#include <glm/geometric.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include <glm/trigonometric.hpp>

namespace
{

constexpr auto DEFAULT_FOV_Y_DEGREES{ 60.f };
constexpr auto MAX_PITCH_DEGREES{ 89.f };

constexpr float maxPitch()
{
    return glm::radians(MAX_PITCH_DEGREES);
}

} // namespace

namespace yar
{

Camera::Camera() : m_yaw{ -glm::half_pi<float>() }, m_fovY{ glm::radians(::DEFAULT_FOV_Y_DEGREES) } {}

glm::vec3 Camera::forward() const
{
    return glm::normalize(
        glm::vec3(std::cos(m_pitch) * std::cos(m_yaw), std::sin(m_pitch), std::cos(m_pitch) * std::sin(m_yaw))
    );
}

glm::vec3 Camera::right() const
{
    return glm::normalize(glm::cross(forward(), WORLD_UP));
}

glm::vec3 Camera::up() const
{
    return glm::cross(right(), forward());
}

void Camera::rotate(float yawDelta, float pitchDelta)
{
    m_yaw = std::fmod(m_yaw + yawDelta, glm::two_pi<float>());
    m_pitch = std::clamp(m_pitch + pitchDelta, -::maxPitch(), ::maxPitch());
}

void Camera::lookAt(const glm::vec3& target)
{
    const auto direction{ glm::normalize(target - m_position) };

    m_yaw = std::atan2(direction.z, direction.x);
    m_pitch = std::clamp(std::asin(std::clamp(direction.y, -1.f, 1.f)), -::maxPitch(), ::maxPitch());
}

} // namespace yar
