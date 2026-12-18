#include "FlyCameraController.hpp"
#include "input/Input.hpp"
#include "scene/Camera.hpp"

#include <GLFW/glfw3.h>
#include <glm/geometric.hpp>
#include <glm/glm.hpp>

namespace yar
{

void FlyCameraController::update(Camera& camera, const Input& input, float deltaTime) const
{
    if(input.mouseCaptured())
    {
        const glm::vec2 delta{ input.mouseDelta() * m_settings.mouseSensitivity };
        camera.rotate(delta.x, -delta.y);
    }

    glm::vec3 direction{ 0.f };
    if(input.keyDown(GLFW_KEY_W))
        direction += camera.forward();
    if(input.keyDown(GLFW_KEY_S))
        direction -= camera.forward();
    if(input.keyDown(GLFW_KEY_D))
        direction += camera.right();
    if(input.keyDown(GLFW_KEY_A))
        direction -= camera.right();
    if(input.keyDown(GLFW_KEY_SPACE))
        direction += camera.up();
    if(input.keyDown(GLFW_KEY_LEFT_CONTROL))
        direction -= camera.up();

    if(glm::dot(direction, direction) > 0.f)
    {
        const float speed{ m_settings.moveSpeed
                           * (input.keyDown(GLFW_KEY_LEFT_SHIFT) ? m_settings.fastMultiplier : 1.f) };
        camera.translate(glm::normalize(direction) * speed * deltaTime);
    }
}

} // namespace yar

