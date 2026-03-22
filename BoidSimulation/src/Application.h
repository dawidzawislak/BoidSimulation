#pragma once

#include "Renderer.h"
#include "Input.h"
#include "VertexBufferLayout.h"
#include "CubeMap.h"
#include "Boid.h"

class Application {
private:
	GLFWwindow* m_window;
	float m_originalWidth, m_originalHeight;
	float m_width, m_height;
	int m_windowPosX, m_windowPosY;
	bool m_fullScreen;
	bool m_cursorDisabled;

	float m_deltaTime;
	float m_lastFrame;

	Renderer m_renderer;
	Camera m_camera;
	Input m_input;

	VertexArray m_boidVA;
	VertexBuffer m_boidVB;
	VertexBufferLayout m_boidLayout;
	IndexBuffer m_boidIB;
	Shader m_boidShader;

	CubeMap m_cubeMap;
	Shader m_cubeMapShader;

	std::vector<Boid> m_boids;

public:
	Application(float width, float height);
	~Application();

	void run();

private:
	void initializeGLFW();
	void initializeGLEW();
	void initializeIMGUI();
	void initializeScene();

	void update();
	void draw();

	void toggleFullscreen();
};

