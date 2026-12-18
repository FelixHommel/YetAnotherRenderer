#pragma once

#include <glm/glm.hpp>

namespace yar
{

class Camera
{
public:
    static constexpr glm::vec3 WORLD_UP{ 0.f, 1.f, 0.f };

    Camera();

    [[nodiscard]] const glm::vec3& position() const noexcept { return m_position; }
    [[nodiscard]] float fovY() const noexcept { return m_fovY; }

    [[nodiscard]] glm::vec3 forward() const;
    [[nodiscard]] glm::vec3 right() const;
    [[nodiscard]] glm::vec3 up() const;

    void setPosition(const glm::vec3& position) noexcept { m_position = position; }
    void translate(const glm::vec3& offset) noexcept { m_position += offset; }

    void rotate(float yawDelta, float pitchDelta);
    void lookAt(const glm::vec3& target);

private:
    glm::vec3 m_position{ 0.f };
    float m_yaw{ 0.f };
    float m_pitch{ 0.f };
    float m_fovY{ 0.f };
};

} // namespace yar
