#include "Input.h"

#include "Renderer.h"

#include <iostream>
#include <imgui/imgui.h>
#include <imgui/imgui_impl_glfw.h>

Input::Input() 
	: m_window(nullptr)
    , m_camera(nullptr)
    , m_firstMouse(true)
    , m_cursorDisabled(nullptr)
    , m_lastX(0.0f)
    , m_lastY(0.0f) {}

void Input::initialize(GLFWwindow* window, Camera* camera, bool* cursorDisabled, float* width, float* height) {
    m_window = window;
    m_camera = camera;
    m_cursorDisabled = cursorDisabled;

    glfwSetWindowUserPointer(m_window, this);

    glfwSetCursorPosCallback(m_window, mouseCallback);
    glfwSetScrollCallback(m_window, scrollCallback);
    glfwSetMouseButtonCallback(m_window, mouseButtonCallback);
    glfwSetKeyCallback(m_window, keyCallback);
    glfwSetCharCallback(m_window, charCallback);
}

void Input::onKeyPressedToggle(int key, std::function<void()> func) {
    ASSERT(m_window != nullptr);
    if (!*m_cursorDisabled && key != GLFW_KEY_C && key != GLFW_KEY_F && key != GLFW_KEY_P)
        return;

    int keyState = glfwGetKey(m_window, key);

    if (keyState == GLFW_PRESS && !m_pressedLastFrame[key]) {
        func();
    }
    m_pressedLastFrame[key] = (keyState == GLFW_PRESS);
}

void Input::onKeyPressed(int key, std::function<void()> func) {
    ASSERT(m_window != nullptr);
    if (!*m_cursorDisabled && key != GLFW_KEY_C && key != GLFW_KEY_F)
        return;

    if (glfwGetKey(m_window, key) == GLFW_PRESS) {
        func();
    }
}

void Input::mouseCallback(GLFWwindow* window, double xposIn, double yposIn) {
    Input* input = static_cast<Input*>(glfwGetWindowUserPointer(window));

    if (ImGui::GetIO().WantCaptureMouse) {
        input->m_firstMouse = true;
        return;
    }

    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);

    if (input->m_firstMouse) {
        input->m_lastX = xpos;
        input->m_lastY = ypos;
        input->m_firstMouse = false;
    }

    float xoffset = xpos - input->m_lastX;
    float yoffset = input->m_lastY - ypos;

    input->m_lastX = xpos;
    input->m_lastY = ypos;

    if (*input->m_cursorDisabled)
        input->m_camera->processMouseMovement(xoffset, yoffset);
}

void Input::scrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
    Input* input = static_cast<Input*>(glfwGetWindowUserPointer(window));

    if (*input->m_cursorDisabled)
        input->m_camera->processMouseScroll(static_cast<float>(yoffset));
    else
        ImGui_ImplGlfw_ScrollCallback(window, xoffset, yoffset);
}

void Input::mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    Input* input = static_cast<Input*>(glfwGetWindowUserPointer(window));

    if (!*input->m_cursorDisabled)
        ImGui_ImplGlfw_MouseButtonCallback(window, button, action, mods);
}

void Input::keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    Input* input = static_cast<Input*>(glfwGetWindowUserPointer(window));

    if (!*input->m_cursorDisabled)
        ImGui_ImplGlfw_KeyCallback(window, key, scancode, action, mods);
}

void Input::charCallback(GLFWwindow* window, unsigned int codepoint) {
    Input* input = static_cast<Input*>(glfwGetWindowUserPointer(window));

    if (!*input->m_cursorDisabled)
        ImGui_ImplGlfw_CharCallback(window, codepoint);
}