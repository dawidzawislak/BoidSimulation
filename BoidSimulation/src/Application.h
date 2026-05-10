#pragma once

#include "Renderer.h"
#include "Input.h"
#include "VertexBufferLayout.h"
#include "CubeMap.h"
#include "Boid.h"

#include <vector>
#include <unordered_map>

#ifndef GLM_ENABLE_EXPERIMENTAL
#define GLM_ENABLE_EXPERIMENTAL
#endif
#include <glm/gtx/hash.hpp>

class Application {
private:
	struct Obstacle {
		glm::vec3 center;
		glm::vec3 halfExtents;
	};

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
	unsigned int m_boidInstanceVBO;
	Shader m_boidShader;

	VertexArray m_obstacleVA;
	VertexBuffer m_obstacleVB;
	VertexBufferLayout m_obstacleLayout;
	IndexBuffer m_obstacleIB;
	unsigned int m_obstacleInstanceVBO;
	Shader m_obstacleShader;

	VertexArray m_groundVA;
	VertexBuffer m_groundVB;
	VertexBufferLayout m_groundLayout;
	IndexBuffer m_groundIB;
	Shader m_groundShader;
	glm::mat4 m_groundModelMatrix;

	CubeMap m_cubeMap;
	Shader m_cubeMapShader;

	std::vector<Boid> m_boids;
	std::vector<Obstacle> m_obstacles;
	std::unordered_map<glm::ivec3, std::vector<std::size_t>> m_grid;
	std::vector<glm::vec3> m_accelerations;
	std::vector<glm::mat4> m_obstacleModelMatrices;
	float m_boidMaxSpeed;
	float m_boidMaxForce;
	float m_neighborRadius;
	float m_separationRadius;
	float m_alignmentWeight;
	float m_cohesionWeight;
	float m_separationWeight;
	float m_worldExtent;
	float m_gridCellSize;

	std::vector<glm::mat4> m_boidModelMatrices;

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

