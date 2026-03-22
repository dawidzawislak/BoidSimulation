#pragma once

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <unordered_map>
#include <string>
#include <functional>

#include "Camera.h"

class Input {
private:
	GLFWwindow* m_window;
	bool* m_cursorDisabled;

	float m_lastX;
	float m_lastY;
	bool m_firstMouse;

	Camera* m_camera;

	std::unordered_map<int, bool> m_pressedLastFrame;

public:
	Input();

	void initialize(GLFWwindow* window, Camera* camera, bool* cursorDisabled, float* width, float* height);

	void onKeyPressedToggle(int key, std::function<void()> func);
	void onKeyPressed(int key, std::function<void()> func);

private:
	static void mouseCallback(GLFWwindow* window, double xposIn, double yposIn);
	static void scrollCallback(GLFWwindow* window, double xoffset, double yoffset);
	static void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);

	static void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
	static void charCallback(GLFWwindow* window, unsigned int codepoint);
};

