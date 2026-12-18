#include "Input.hpp"
#include "graphics/Window.hpp"

#include <GLFW/glfw3.h>
#include <cstddef>
#include <glm/glm.hpp>

namespace yar
{

Input::Input(Window& window) : m_window{ window.handle() }
{
    update();
}

void Input::update()
{
    m_previous = m_current;

    for(int key{ GLFW_KEY_SPACE }; key <= GLFW_KEY_LAST; ++key)
        m_current.at(static_cast<std::size_t>(key)) = glfwGetKey(m_window, key) == GLFW_PRESS;

    double x{ 0.0 };
    double y{ 0.0 };
    glfwGetCursorPos(m_window, &x, &y);
    const glm::dvec2 cursor{ x, y };

    m_mouseDelta = (m_mouseCaptured && m_hasLastCurosr) ? glm::vec2(cursor - m_lastCurosr) : glm::vec2(0.f);
    m_lastCurosr = cursor;
    m_hasLastCurosr = true;
}

bool Input::keyDown(int key) const
{
    return m_current.at(static_cast<std::size_t>(key));
}

bool Input::keyPresed(int key) const
{
    const auto index{ static_cast<std::size_t>(key) };

    return m_current.at(index) && !m_previous.at(index);
}

void Input::setCaptureMouse(bool captured)
{
    if(captured == m_mouseCaptured)
        return;

    m_mouseCaptured = captured;
    glfwSetInputMode(m_window, GLFW_CURSOR, captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);

    if(glfwRawMouseMotionSupported() == GLFW_TRUE)
        glfwSetInputMode(m_window, GLFW_RAW_MOUSE_MOTION, captured ? GLFW_TRUE : GLFW_FALSE);

    m_hasLastCurosr = false;
}

} // namespace yar

