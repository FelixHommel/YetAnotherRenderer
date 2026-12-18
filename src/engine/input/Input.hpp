#pragma once

#include "graphics/Window.hpp"

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

#include <array>
#include <cstddef>

namespace yar
{

class Input
{
public:
    explicit Input(Window& window);

    void update();

    [[nodiscard]] bool keyDown(int key) const;
    [[nodiscard]] bool keyPresed(int key) const;

    [[nodiscard]] glm::vec2 mouseDelta() const noexcept { return m_mouseDelta; }
    [[nodiscard]] bool mouseCaptured() const noexcept { return m_mouseCaptured; }
    void setCaptureMouse(bool captured);

private:
    static constexpr std::size_t KEY_COUNT{ GLFW_KEY_LAST + 1 };

    GLFWwindow* m_window;
    std::array<bool, KEY_COUNT> m_current{};
    std::array<bool, KEY_COUNT> m_previous{};
    glm::dvec2 m_lastCurosr{ 0.0 };
    glm::vec2 m_mouseDelta{ 0.f };
    bool m_hasLastCurosr{ false };
    bool m_mouseCaptured{ false };
};

} // namespace yar

