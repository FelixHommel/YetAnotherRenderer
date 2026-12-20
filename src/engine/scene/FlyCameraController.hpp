#pragma once

#include "input/Input.hpp"
#include "scene/Camera.hpp"

#include <utility>

namespace yar
{

struct FlyCameraSettings
{
    float moveSpeed;
    float fastMultiplier;
    float mouseSensitivity;
};

class FlyCameraController
{
public:
    explicit FlyCameraController(FlyCameraSettings settings) noexcept : m_settings{ std::move(settings) } {}

    void update(Camera& camera, const Input& input, float deltaTime) const;

private:
    FlyCameraSettings m_settings;
};

} // namespace yar

