#include "Application.h"
#include "Renderer.h"

#include <iostream>
#include <random>
#include <algorithm>
#include <unordered_map>
#include <cmath>

#include <imgui/imgui.h>
#include <imgui/imgui_impl_glfw.h>
#include <imgui/imgui_impl_opengl3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

Application::Application(float width, float height)
	: m_width(width)
	, m_height(height)
	, m_originalWidth(width)
	, m_originalHeight(height)
	, m_deltaTime(0.0f)
	, m_lastFrame(0.0f)
	, m_fullScreen(false)
	, m_cursorDisabled(false)
	, m_boidInstanceVBO(0)
	, m_obstacleInstanceVBO(0)
	, m_attractorInstanceVBO(0)
	, m_boidMaxSpeed(6.5f)
	, m_boidMaxForce(6.0f)
	, m_neighborRadius(8.0f)
	, m_separationRadius(3.5f)
	, m_alignmentWeight(1.5f)
	, m_cohesionWeight(1.1f)
	, m_separationWeight(1.8f)
	, m_attractorForce(6.0f)
	, m_worldExtent(32.0f)
	, m_gridCellSize(8.0f)
	, m_simulationPaused(false) {
	initializeGLFW();

	m_window = glfwCreateWindow(width, height, "Boid Simulation", nullptr, nullptr);
	if (!m_window) {
		glfwTerminate();
		std::cerr << "GLFW window creation failed" << std::endl;
		ASSERT(false);
	}
	glfwMakeContextCurrent(m_window);

	initializeGLEW();
	initializeIMGUI();
	initializeScene();
	m_input.initialize(m_window, &m_camera, &m_cursorDisabled, &m_width, &m_height);
}

Application::~Application() {
	if (m_boidInstanceVBO != 0) {
		GLCall(glDeleteBuffers(1, &m_boidInstanceVBO));
		m_boidInstanceVBO = 0;
	}
	if (m_obstacleInstanceVBO != 0) {
		GLCall(glDeleteBuffers(1, &m_obstacleInstanceVBO));
		m_obstacleInstanceVBO = 0;
	}
	if (m_attractorInstanceVBO != 0) {
		GLCall(glDeleteBuffers(1, &m_attractorInstanceVBO));
		m_attractorInstanceVBO = 0;
	}

	{
		m_boidVA = VertexArray();
		m_boidVB = VertexBuffer();
		m_boidIB = IndexBuffer();
		m_boidShader = Shader();
		m_obstacleVA = VertexArray();
		m_obstacleVB = VertexBuffer();
		m_obstacleIB = IndexBuffer();
		m_obstacleShader = Shader();
		m_attractorVA = VertexArray();
		m_attractorVB = VertexBuffer();
		m_attractorIB = IndexBuffer();
		m_attractorShader = Shader();
		m_groundVA = VertexArray();
		m_groundVB = VertexBuffer();
		m_groundIB = IndexBuffer();
		m_groundShader = Shader();
		m_cubeMap = CubeMap();
		m_cubeMapShader = Shader();
	}

	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext();

	glfwDestroyWindow(m_window);
	glfwTerminate();
}

void Application::run() {
	while (!glfwWindowShouldClose(m_window)) {
		float currentFrame = static_cast<float>(glfwGetTime());
		m_deltaTime = currentFrame - m_lastFrame;
		m_lastFrame = currentFrame;

		update();

		m_renderer.clear();

		ImGui_ImplOpenGL3_NewFrame();
		ImGui_ImplGlfw_NewFrame();
		ImGui::NewFrame();

		draw();

		ImGui::Render();
		ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

		glfwSwapBuffers(m_window);
		glfwPollEvents();
	}
}

void Application::initializeGLFW() {
	if (!glfwInit()) {
		std::cerr << "GLFW initialization failed" << std::endl;
		ASSERT(false);
	}

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
}

void Application::initializeGLEW() {
	if (glewInit() != GLEW_OK) {
		std::cerr << "GLEW initialization failed!" << std::endl;
		ASSERT(false);
	}

	glViewport(0, 0, m_width, m_height);
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_CULL_FACE);
	glCullFace(GL_BACK);
}

void Application::initializeIMGUI() {
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO();
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;

	ImGui_ImplGlfw_InitForOpenGL(m_window, false);
	ImGui_ImplOpenGL3_Init();
}

void Application::initializeScene() {
	m_boidVA.initialize();

	std::vector<unsigned int> indices = {
		// ===== BOX =====
		4,5,6,  6,7,4,
		0,2,1,  2,0,3,
		0,4,7,  7,3,0,
		1,6,5,  6,1,2,
		3,7,6,  6,2,3,
		0,5,4,  5,0,1,

		// ===== BOID =====
		8,9,10,
		8,10,11,
		8,11,12,
		8,12,9,

		9,11,10,
		9,12,11,

		13,15,14,
		15,19,14,
		15,13,19,

		16,17,18,
		19,18,17,
		19,16,18
	};

	struct Vertex {
		glm::vec3 position;
		glm::vec3 normal;
	};

	std::vector<Vertex> vertices = {
		// ===== BOX =====
		{{-4, -0.3, -0.3}, {-1, -1, -1}}, // 0
		{{ 1, -0.75, -0.5}, { 1, -1, -1}}, // 1
		{{ 1,  0.75, -0.75}, { 1,  1, -1}}, // 2
		{{-4,  0.3, -0.3}, {-1,  1, -1}}, // 3
		{{-4, -0.3,  0.3}, {-1, -1,  1}}, // 4
		{{ 1, -0.75,  0.5}, { 1, -1,  1}}, // 5
		{{ 1,  0.75,  0.75}, { 1,  1,  1}}, // 6
		{{-4,  0.3,  0.3}, {-1,  1,  1}}, // 7

		// ===== BOID =====
		{{2.5,  0,  0}, { 1, 0, 0}}, // 8  (top / apex)
		{{1,  1,  0}, { 0, 1, 0}},  // 9
		{{1,  0,  1}, { 0, 0, 1}},  // 10
		{{1, -1,  0}, { 0,-1, 0}},  // 11
		{{1,  0, -1}, { 0, 0,-1}},   // 12

		// ==== WINGS =====
		{{ 1.0f,  0.0f, 0.0f },  {0.0f, 0.0f, 1.0f} },  // right tip
		{{ -3.0f,  0.0f, 0.0f},  {0.0f, 0.0f, 1.0f}},  // left tip
		{{ 0.0f,  0.0f, 6.0f},  {0.0f, 0.0f, 1.0f }},  // tip

		{ { 1.0f,  0.0f, 0.0f },  {0.0f, 0.0f, -1.0f} },  // right tip
		{{ -3.0f,  0.0f, 0.0f},  {0.0f, 0.0f, -1.0f}},  // left tip
		{{0.0f,  0.0f, -6.0f},  {0.0f, 0.0f, -1.0f }},  // tip

		{ { 0.5f,  0.3f, 0.0f },  {0.0f, 1.0f, 0.0f } }  // top
	};

	m_boidVB.initialize(&vertices[0].position[0], 20 * sizeof(Vertex));
	m_boidLayout.push<float>(3);
	m_boidLayout.push<float>(3);
	m_boidVA.addBuffer(m_boidVB, m_boidLayout);
	m_boidIB.initialize(&indices[0], indices.size());

	m_boidShader.initialize("res/shaders/basic.shader");

	m_obstacleVA.initialize();

	std::vector<unsigned int> obstacleIndices = {
		0, 1, 2, 2, 3, 0,
		4, 5, 6, 6, 7, 4,
		8, 9, 10, 10, 11, 8,
		12, 13, 14, 14, 15, 12,
		16, 17, 18, 18, 19, 16,
		20, 21, 22, 22, 23, 20
	};

	std::vector<Vertex> obstacleVertices = {
		// Front
		{{-1.0f, -1.0f,  1.0f}, {0.0f, 0.0f, 1.0f}},
		{{ 1.0f, -1.0f,  1.0f}, {0.0f, 0.0f, 1.0f}},
		{{ 1.0f,  1.0f,  1.0f}, {0.0f, 0.0f, 1.0f}},
		{{-1.0f,  1.0f,  1.0f}, {0.0f, 0.0f, 1.0f}},
		// Back
		{{ 1.0f, -1.0f, -1.0f}, {0.0f, 0.0f,-1.0f}},
		{{-1.0f, -1.0f, -1.0f}, {0.0f, 0.0f,-1.0f}},
		{{-1.0f,  1.0f, -1.0f}, {0.0f, 0.0f,-1.0f}},
		{{ 1.0f,  1.0f, -1.0f}, {0.0f, 0.0f,-1.0f}},
		// Left
		{{-1.0f, -1.0f, -1.0f}, {-1.0f, 0.0f, 0.0f}},
		{{-1.0f, -1.0f,  1.0f}, {-1.0f, 0.0f, 0.0f}},
		{{-1.0f,  1.0f,  1.0f}, {-1.0f, 0.0f, 0.0f}},
		{{-1.0f,  1.0f, -1.0f}, {-1.0f, 0.0f, 0.0f}},
		// Right
		{{ 1.0f, -1.0f,  1.0f}, {1.0f, 0.0f, 0.0f}},
		{{ 1.0f, -1.0f, -1.0f}, {1.0f, 0.0f, 0.0f}},
		{{ 1.0f,  1.0f, -1.0f}, {1.0f, 0.0f, 0.0f}},
		{{ 1.0f,  1.0f,  1.0f}, {1.0f, 0.0f, 0.0f}},
		// Top
		{{-1.0f,  1.0f,  1.0f}, {0.0f, 1.0f, 0.0f}},
		{{ 1.0f,  1.0f,  1.0f}, {0.0f, 1.0f, 0.0f}},
		{{ 1.0f,  1.0f, -1.0f}, {0.0f, 1.0f, 0.0f}},
		{{-1.0f,  1.0f, -1.0f}, {0.0f, 1.0f, 0.0f}},
		// Bottom
		{{-1.0f, -1.0f, -1.0f}, {0.0f,-1.0f, 0.0f}},
		{{ 1.0f, -1.0f, -1.0f}, {0.0f,-1.0f, 0.0f}},
		{{ 1.0f, -1.0f,  1.0f}, {0.0f,-1.0f, 0.0f}},
		{{-1.0f, -1.0f,  1.0f}, {0.0f,-1.0f, 0.0f}}
	};

	m_obstacleVB.initialize(&obstacleVertices[0].position[0], obstacleVertices.size() * sizeof(Vertex));
	m_obstacleLayout.push<float>(3);
	m_obstacleLayout.push<float>(3);
	m_obstacleVA.addBuffer(m_obstacleVB, m_obstacleLayout);
	m_obstacleIB.initialize(&obstacleIndices[0], obstacleIndices.size());
	m_obstacleShader.initialize("res/shaders/basic.shader");

	m_attractorVA.initialize();
	m_attractorVB.initialize(&obstacleVertices[0].position[0], obstacleVertices.size() * sizeof(Vertex));
	m_attractorLayout.push<float>(3);
	m_attractorLayout.push<float>(3);
	m_attractorVA.addBuffer(m_attractorVB, m_attractorLayout);
	m_attractorIB.initialize(&obstacleIndices[0], obstacleIndices.size());
	m_attractorShader.initialize("res/shaders/basic.shader");

	m_groundVA.initialize();
	m_groundVB.initialize(&obstacleVertices[0].position[0], obstacleVertices.size() * sizeof(Vertex));
	m_groundLayout.push<float>(3);
	m_groundLayout.push<float>(3);
	m_groundVA.addBuffer(m_groundVB, m_groundLayout);
	m_groundIB.initialize(&obstacleIndices[0], obstacleIndices.size());
	m_groundShader.initialize("res/shaders/basic_noninstanced.shader");
	m_groundModelMatrix = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -0.5f, 0.0f));
	m_groundModelMatrix = glm::scale(m_groundModelMatrix, glm::vec3(m_worldExtent, 0.5f, m_worldExtent));

	const float wallHalfWidth = 32.0f;
	const float wallHalfHeight = 16.0f;
	const float wallHalfThickness = 0.8f;
	const float gapHalfSize = 4.0f;
	const float wallCenterY = wallHalfHeight;

	const float dividerHalfWidth = 1.5f;
	const float sideHalfWidth = (wallHalfWidth - dividerHalfWidth - (2.0f * gapHalfSize)) * 0.5f;
	const float sideCenterOffsetX = dividerHalfWidth + gapHalfSize + sideHalfWidth;
	const float capHalfHeight = (wallHalfHeight - gapHalfSize) * 0.5f;
	const float bottomCenterY = wallCenterY - gapHalfSize - capHalfHeight;
	const float topCenterY = wallCenterY + gapHalfSize + capHalfHeight;

	m_obstacles = {
		{{ 0.0f, bottomCenterY, 0.0f }, { wallHalfWidth, capHalfHeight, wallHalfThickness }},
		{{ 0.0f, topCenterY, 0.0f }, { wallHalfWidth, capHalfHeight, wallHalfThickness }},
		{{-sideCenterOffsetX, wallCenterY, 0.0f }, { sideHalfWidth, gapHalfSize, wallHalfThickness }},
		{{ 0.0f, wallCenterY, 0.0f }, { dividerHalfWidth, gapHalfSize, wallHalfThickness }},
		{{ sideCenterOffsetX, wallCenterY, 0.0f }, { sideHalfWidth, gapHalfSize, wallHalfThickness }}
	};

	m_attractors = {
		{{ 0.0f, wallCenterY, -12.0f }, { 1.2f, 1.2f, 1.2f }, 1.0f, 24.0f },
		//{{ 0.0f, wallCenterY,  11.0f }, { 1.2f, 1.2f, 1.2f }, 1.0f, 24.0f }
	};

	m_obstacleModelMatrices.resize(m_obstacles.size(), glm::mat4(1.0f));
	m_attractorModelMatrices.resize(m_attractors.size(), glm::mat4(1.0f));

	m_camera.setPosition(glm::vec3(0.0f, 40.0f, 0.0f));

	m_cubeMap.initialize({
		"res/textures/cubemap/right.jpg",
		"res/textures/cubemap/left.jpg",
		"res/textures/cubemap/top.jpg",
		"res/textures/cubemap/bottom.jpg",
		"res/textures/cubemap/front.jpg",
		"res/textures/cubemap/back.jpg"
	});

	m_cubeMapShader.initialize("res/shaders/cubemap.shader");

	std::mt19937 rng(std::random_device{}());
	std::uniform_real_distribution<float> posDistX(-m_worldExtent * 0.65f, m_worldExtent * 0.65f);
	std::uniform_real_distribution<float> posDistY(0.3f, m_worldExtent * 0.35f);

	float attractorAverageZ = 0.0f;
	for (const Attractor& attractor : m_attractors) {
		attractorAverageZ += attractor.center.z;
	}
	if (!m_attractors.empty()) {
		attractorAverageZ /= static_cast<float>(m_attractors.size());
	}

	const float spawnWallMargin = 2.0f;
	std::uniform_real_distribution<float> posDistZ(
		(attractorAverageZ <= 0.0f) ? spawnWallMargin : -m_worldExtent * 0.65f,
		(attractorAverageZ <= 0.0f) ? m_worldExtent * 0.65f : -spawnWallMargin
	);
	std::uniform_real_distribution<float> velDist(-1.0f, 1.0f);

	constexpr std::size_t initialBoidCount = 1000;
	m_boids.clear();
	m_boids.reserve(initialBoidCount);
	m_boidModelMatrices.resize(initialBoidCount, glm::mat4(1.0f));

	m_grid.reserve(initialBoidCount);
	m_accelerations = std::vector<glm::vec3>(initialBoidCount);

	for (std::size_t i = 0; i < initialBoidCount; ++i) {
		glm::vec3 position(posDistX(rng), posDistY(rng), posDistZ(rng));
		glm::vec3 velocity(velDist(rng), velDist(rng) * 0.4f, velDist(rng));
		if (glm::length(velocity) < 0.001f) {
			velocity = glm::vec3(1.0f, 0.0f, 0.0f);
		}
		velocity = glm::normalize(velocity) * (m_boidMaxSpeed * 0.65f);
		m_boids.emplace_back(position, velocity);
	}

	m_gridCellSize = std::max(m_neighborRadius, 1.0f);

	GLCall(glGenBuffers(1, &m_obstacleInstanceVBO));
	m_obstacleVA.bind();
	GLCall(glBindBuffer(GL_ARRAY_BUFFER, m_obstacleInstanceVBO));
	GLCall(glBufferData(GL_ARRAY_BUFFER, m_obstacleModelMatrices.size() * sizeof(glm::mat4), nullptr, GL_DYNAMIC_DRAW));

	constexpr unsigned int obstacleMatrixAttribLocation = 2;
	for (unsigned int i = 0; i < 4; ++i) {
		GLCall(glEnableVertexAttribArray(obstacleMatrixAttribLocation + i));
		GLCall(glVertexAttribPointer(
			obstacleMatrixAttribLocation + i,
			4,
			GL_FLOAT,
			GL_FALSE,
			sizeof(glm::mat4),
			reinterpret_cast<const void*>(sizeof(glm::vec4) * i)
		));
		GLCall(glVertexAttribDivisor(obstacleMatrixAttribLocation + i, 1));
	}
	GLCall(glBindBuffer(GL_ARRAY_BUFFER, 0));
	m_obstacleVA.unbind();

	GLCall(glGenBuffers(1, &m_attractorInstanceVBO));
	m_attractorVA.bind();
	GLCall(glBindBuffer(GL_ARRAY_BUFFER, m_attractorInstanceVBO));
	GLCall(glBufferData(GL_ARRAY_BUFFER, m_attractorModelMatrices.size() * sizeof(glm::mat4), nullptr, GL_DYNAMIC_DRAW));

	constexpr unsigned int attractorMatrixAttribLocation = 2;
	for (unsigned int i = 0; i < 4; ++i) {
		GLCall(glEnableVertexAttribArray(attractorMatrixAttribLocation + i));
		GLCall(glVertexAttribPointer(
			attractorMatrixAttribLocation + i,
			4,
			GL_FLOAT,
			GL_FALSE,
			sizeof(glm::mat4),
			reinterpret_cast<const void*>(sizeof(glm::vec4) * i)
		));
		GLCall(glVertexAttribDivisor(attractorMatrixAttribLocation + i, 1));
	}
	GLCall(glBindBuffer(GL_ARRAY_BUFFER, 0));
	m_attractorVA.unbind();

	GLCall(glGenBuffers(1, &m_boidInstanceVBO));
	m_boidVA.bind();
	GLCall(glBindBuffer(GL_ARRAY_BUFFER, m_boidInstanceVBO));
	GLCall(glBufferData(GL_ARRAY_BUFFER, m_boidModelMatrices.size() * sizeof(glm::mat4), nullptr, GL_STATIC_DRAW));

	constexpr unsigned int matrixAttribLocation = 2;
	for (unsigned int i = 0; i < 4; ++i) {
		GLCall(glEnableVertexAttribArray(matrixAttribLocation + i));
		GLCall(glVertexAttribPointer(
			matrixAttribLocation + i,
			4,
			GL_FLOAT,
			GL_FALSE,
			sizeof(glm::mat4),
			reinterpret_cast<const void*>(sizeof(glm::vec4) * i)
		));
		GLCall(glVertexAttribDivisor(matrixAttribLocation + i, 1));
	}
	GLCall(glBindBuffer(GL_ARRAY_BUFFER, 0));
	m_boidVA.unbind();
}

void Application::update() {
	float dt = std::clamp(m_deltaTime, 0.0f, 0.05f);
	if (m_boids.empty()) {
		return;
	}

	m_gridCellSize = std::max(m_neighborRadius, 1.0f);
	m_separationRadius = std::min(m_separationRadius, m_neighborRadius);

	m_input.onKeyPressed(GLFW_KEY_ESCAPE, [=]() {
		glfwSetWindowShouldClose(m_window, true);
	});
	m_input.onKeyPressedToggle(GLFW_KEY_C, [=]() {
		m_cursorDisabled = !m_cursorDisabled;

		if (m_cursorDisabled)
			glfwSetInputMode(m_window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
		else
			glfwSetInputMode(m_window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
	});
	m_input.onKeyPressedToggle(GLFW_KEY_F, [=]() {
		toggleFullscreen();
	});
	m_input.onKeyPressedToggle(GLFW_KEY_P, [=]() {
		m_simulationPaused = !m_simulationPaused;
	});
	m_input.onKeyPressed(GLFW_KEY_W, [=]() {
		m_camera.processKeyboard(CameraMovement::FORWARD, m_deltaTime);
	});

	m_input.onKeyPressed(GLFW_KEY_S, [=]() {
		m_camera.processKeyboard(CameraMovement::BACKWARD, m_deltaTime);
	});

	m_input.onKeyPressed(GLFW_KEY_A, [=]() {
		m_camera.processKeyboard(CameraMovement::LEFT, m_deltaTime);
	});

	m_input.onKeyPressed(GLFW_KEY_D, [=]() {
		m_camera.processKeyboard(CameraMovement::RIGHT, m_deltaTime);
	});
	m_input.onKeyPressed(GLFW_KEY_SPACE, [=]() {
		m_camera.processKeyboard(CameraMovement::UP, m_deltaTime);
	});
	m_input.onKeyPressed(GLFW_KEY_LEFT_SHIFT, [=]() {
		m_camera.processKeyboard(CameraMovement::DOWN, m_deltaTime);
	});

	if (!m_simulationPaused) {
		auto cellCoord = [&](const glm::vec3& position) {
			return glm::ivec3(
				static_cast<int>(std::floor(position.x / m_gridCellSize)),
				static_cast<int>(std::floor(position.y / m_gridCellSize)),
				static_cast<int>(std::floor(position.z / m_gridCellSize))
			);
		};

	std::vector<glm::ivec3> boidCells(m_boids.size());

	for (std::size_t i = 0; i < m_boids.size(); ++i) {
		glm::ivec3 cell = cellCoord(m_boids[i].getPosition());
		boidCells[i] = cell;
		auto& cellBoids = m_grid[cell];
		if (cellBoids.empty())
			cellBoids.reserve(20);
		cellBoids.push_back(i);
	}

	const float neighborRadiusSquared = m_neighborRadius * m_neighborRadius;
	const float separationRadiusSquared = m_separationRadius * m_separationRadius;
	const float obstacleInfluenceRadius = 7.0f;
	const float obstacleInfluenceRadiusSquared = obstacleInfluenceRadius * obstacleInfluenceRadius;
	const float boidCollisionRadius = 0.75f;

	for (std::size_t i = 0; i < m_boids.size(); ++i) {
		const glm::vec3 currentPosition = m_boids[i].getPosition();
		const glm::vec3 currentVelocity = m_boids[i].getVelocity();

		glm::vec3 alignment(0.0f);
		glm::vec3 cohesionCenter(0.0f);
		glm::vec3 separation(0.0f);

		int neighborCount = 0;
		int separationCount = 0;

		const glm::ivec3 baseCell = boidCells[i];
		for (int dx = -1; dx <= 1; ++dx) {
			for (int dy = -1; dy <= 1; ++dy) {
				for (int dz = -1; dz <= 1; ++dz) {
					const glm::ivec3 neighborCell = baseCell + glm::ivec3(dx, dy, dz);
					auto cellIt = m_grid.find(neighborCell);
					if (cellIt == m_grid.end()) {
						continue;
					}

					const auto& neighborBoids = cellIt->second;
					for (std::size_t neighborIndex : neighborBoids) {
						if (neighborIndex == i) {
							continue;
						}

						const Boid& neighborBoid = m_boids[neighborIndex];
						const glm::vec3& neighborPosition = neighborBoid.getPosition();

						float toNeighborDx = neighborPosition.x - currentPosition.x;
						float toNeighborDy = neighborPosition.y - currentPosition.y;
						float toNeighborDz = neighborPosition.z - currentPosition.z;
						
						const float distanceSquared = toNeighborDx * toNeighborDx + toNeighborDy * toNeighborDy + toNeighborDz * toNeighborDz;
						if (distanceSquared < 1e-8f || distanceSquared > neighborRadiusSquared) {
							continue;
						}

						alignment += neighborBoid.getVelocity();
						cohesionCenter += neighborPosition;
						++neighborCount;

						if (distanceSquared < separationRadiusSquared) {
							separation += (currentPosition - neighborPosition) / distanceSquared;
							++separationCount;
						}
					}
				}
			}
		}

		auto steerTowards = [&](const glm::vec3& desiredDirection, float maxForceScale) {
			if (glm::length(desiredDirection) < 1e-5f) {
				return glm::vec3(0.0f);
			}
			glm::vec3 desiredVelocity = glm::normalize(desiredDirection) * m_boidMaxSpeed;
			glm::vec3 steering = desiredVelocity - currentVelocity;
			float maxForce = m_boidMaxForce * maxForceScale;
			float steeringLength = glm::length(steering);
			if (steeringLength > maxForce) {
				steering = (steering / steeringLength) * maxForce;
			}
			return steering;
		};

		glm::vec3 alignmentForce(0.0f);
		glm::vec3 cohesionForce(0.0f);
		glm::vec3 separationForce(0.0f);
		glm::vec3 obstacleForce(0.0f);
		glm::vec3 attractorForce(0.0f);
		float obstaclePriority = 0.0f;

		if (neighborCount > 0) {
			alignment /= static_cast<float>(neighborCount);
			cohesionCenter /= static_cast<float>(neighborCount);

			alignmentForce = steerTowards(alignment, 1.0f);
			cohesionForce = steerTowards(cohesionCenter - currentPosition, 1.0f);
		}

		if (separationCount > 0) {
			separation /= static_cast<float>(separationCount);
			separationForce = steerTowards(separation, 1.2f);
		}

		for (const Obstacle& obstacle : m_obstacles) {
			const glm::vec3 expandedHalfExtents = obstacle.halfExtents + glm::vec3(boidCollisionRadius);
			const glm::vec3 minCorner = obstacle.center - expandedHalfExtents;
			const glm::vec3 maxCorner = obstacle.center + expandedHalfExtents;
			const glm::vec3 closestPoint = glm::clamp(currentPosition, minCorner, maxCorner);
			glm::vec3 escapeVector = currentPosition - closestPoint;
			float escapeDistanceSquared = glm::dot(escapeVector, escapeVector);
			glm::vec3 toObstacle = closestPoint - currentPosition;
			bool movingTowardObstacle = glm::dot(currentVelocity, toObstacle) > 0.0f;

			if (escapeDistanceSquared < 1e-8f) {
				glm::vec3 fromCenter = currentPosition - obstacle.center;
				if (glm::length(fromCenter) < 1e-5f) {
					glm::vec3 toFaces = obstacle.halfExtents - glm::abs(currentPosition - obstacle.center);
					if (toFaces.x <= toFaces.y && toFaces.x <= toFaces.z) {
						fromCenter = glm::vec3((currentPosition.x >= obstacle.center.x) ? 1.0f : -1.0f, 0.0f, 0.0f);
					}
					else if (toFaces.y <= toFaces.z) {
						fromCenter = glm::vec3(0.0f, (currentPosition.y >= obstacle.center.y) ? 1.0f : -1.0f, 0.0f);
					}
					else {
						fromCenter = glm::vec3(0.0f, 0.0f, (currentPosition.z >= obstacle.center.z) ? 1.0f : -1.0f);
					}
				}

				obstacleForce += steerTowards(fromCenter, 2.5f);
				continue;
			}

			if (escapeDistanceSquared < obstacleInfluenceRadiusSquared && movingTowardObstacle) {
				float escapeDistance = std::sqrt(escapeDistanceSquared);
				float influenceFactor = 1.0f - (escapeDistance / obstacleInfluenceRadius);

				glm::vec3 awayDir = escapeVector / escapeDistance;
				glm::vec3 velocityDir = glm::length(currentVelocity) > 1e-5f
					? glm::normalize(currentVelocity)
					: glm::vec3(0.0f);
				float headingFactor = glm::max(0.0f, -glm::dot(velocityDir, awayDir));

				glm::vec3 desiredAvoidDir = awayDir + 0.35f * velocityDir;
				float threat = influenceFactor * headingFactor;
				obstaclePriority = glm::max(obstaclePriority, threat);
				obstacleForce += steerTowards(desiredAvoidDir, 3.0f) * threat;
			}
		}

		for (const Attractor& attractor : m_attractors) {
			glm::vec3 toAttractor = attractor.center - currentPosition;
			float distanceSquared = glm::dot(toAttractor, toAttractor);
			float influenceRadiusSquared = attractor.influenceRadius * attractor.influenceRadius;
			if (distanceSquared < 1e-6f || distanceSquared > influenceRadiusSquared) {
				continue;
			}

			float distance = std::sqrt(distanceSquared);
			float influence = 1.0f - (distance / attractor.influenceRadius);
			float weightedAttraction = influence * attractor.strength * m_attractorForce;
			attractorForce += steerTowards(toAttractor, 1.4f + weightedAttraction) * weightedAttraction;
		}

		glm::vec3 boundaryForce(0.0f);
		if (currentPosition.x > m_worldExtent) boundaryForce.x -= m_boidMaxForce;
		if (currentPosition.x < -m_worldExtent) boundaryForce.x += m_boidMaxForce;
		if (currentPosition.y > m_worldExtent * 0.55f) boundaryForce.y -= m_boidMaxForce;
		if (currentPosition.y < 0.0f) boundaryForce.y += m_boidMaxForce;
		if (currentPosition.z > m_worldExtent) boundaryForce.z -= m_boidMaxForce;
		if (currentPosition.z < -m_worldExtent) boundaryForce.z += m_boidMaxForce;

		const glm::vec3 flockForce =
			m_alignmentWeight * alignmentForce +
			m_cohesionWeight * cohesionForce +
			m_separationWeight * separationForce;
		const glm::vec3 socialForce = flockForce + attractorForce;

		if (obstaclePriority > 0.0f) {
			float avoidBlend = glm::clamp(obstaclePriority * 1.35f, 0.0f, 1.0f);
			m_accelerations[i] =
				(1.0f - avoidBlend) * socialForce +
				(1.8f * avoidBlend) * obstacleForce +
				0.55f * boundaryForce;
		}
		else {
			m_accelerations[i] =
				socialForce +
				obstacleForce +
				0.55f * boundaryForce;
		}
	}

	for (std::size_t i = 0; i < m_boids.size(); ++i) {
		m_boids[i].integrate(m_accelerations[i], dt, m_boidMaxSpeed);

		glm::vec3 correctedPosition = m_boids[i].getPosition();
		glm::vec3 correctedVelocity = m_boids[i].getVelocity();

		if (correctedPosition.y < 0.0f) {
			correctedPosition.y = 0.0f;
			if (correctedVelocity.y < 0.0f) {
				correctedVelocity.y = 0.0f;
			}
		}

		for (const Obstacle& obstacle : m_obstacles) {
			const glm::vec3 expandedHalfExtents = obstacle.halfExtents + glm::vec3(boidCollisionRadius);
			const glm::vec3 minCorner = obstacle.center - expandedHalfExtents;
			const glm::vec3 maxCorner = obstacle.center + expandedHalfExtents;
			if (
				correctedPosition.x < minCorner.x || correctedPosition.x > maxCorner.x ||
				correctedPosition.y < minCorner.y || correctedPosition.y > maxCorner.y ||
				correctedPosition.z < minCorner.z || correctedPosition.z > maxCorner.z
			) {
				continue;
			}

			const glm::vec3 local = correctedPosition - obstacle.center;
			const float penetrationX = expandedHalfExtents.x - std::abs(local.x);
			const float penetrationY = expandedHalfExtents.y - std::abs(local.y);
			const float penetrationZ = expandedHalfExtents.z - std::abs(local.z);
			glm::vec3 collisionNormal(0.0f);

			if (penetrationX <= penetrationY && penetrationX <= penetrationZ) {
				const float sign = (local.x >= 0.0f) ? 1.0f : -1.0f;
				correctedPosition.x = obstacle.center.x + sign * expandedHalfExtents.x;
				collisionNormal = glm::vec3(sign, 0.0f, 0.0f);
			}
			else if (penetrationY <= penetrationZ) {
				const float sign = (local.y >= 0.0f) ? 1.0f : -1.0f;
				correctedPosition.y = obstacle.center.y + sign * expandedHalfExtents.y;
				collisionNormal = glm::vec3(0.0f, sign, 0.0f);
			}
			else {
				const float sign = (local.z >= 0.0f) ? 1.0f : -1.0f;
				correctedPosition.z = obstacle.center.z + sign * expandedHalfExtents.z;
				collisionNormal = glm::vec3(0.0f, 0.0f, sign);
			}

			float inwardComponent = glm::dot(correctedVelocity, collisionNormal);
			if (inwardComponent < 0.0f) {
				correctedVelocity = glm::reflect(correctedVelocity, collisionNormal);
				float correctedSpeed = glm::length(correctedVelocity);
				if (correctedSpeed > 1e-5f) {
					correctedVelocity = glm::normalize(correctedVelocity) * glm::max(correctedSpeed, m_boidMaxSpeed * 0.45f);
				}
			}
		}

		m_boids[i].setPosition(correctedPosition);
		m_boids[i].setVelocity(correctedVelocity);
	}
	}

	if (m_boidModelMatrices.size() != m_boids.size()) {
		m_boidModelMatrices.resize(m_boids.size(), glm::mat4(1.0f));
		GLCall(glBindBuffer(GL_ARRAY_BUFFER, m_boidInstanceVBO));
		GLCall(glBufferData(GL_ARRAY_BUFFER, m_boidModelMatrices.size() * sizeof(glm::mat4), nullptr, GL_DYNAMIC_DRAW));
		GLCall(glBindBuffer(GL_ARRAY_BUFFER, 0));
	}

	for (std::size_t i = 0; i < m_boids.size(); ++i) {
		m_boidModelMatrices[i] = glm::scale(m_boids[i].getModelMatrix(), glm::vec3(0.11f, 0.11f, 0.11f));
	}

	for (std::size_t i = 0; i < m_obstacles.size(); ++i) {
		m_obstacleModelMatrices[i] = glm::translate(glm::mat4(1.0f), m_obstacles[i].center);
		m_obstacleModelMatrices[i] = glm::scale(m_obstacleModelMatrices[i], m_obstacles[i].halfExtents);
	}

	for (std::size_t i = 0; i < m_attractors.size(); ++i) {
		m_attractorModelMatrices[i] = glm::translate(glm::mat4(1.0f), m_attractors[i].center);
		m_attractorModelMatrices[i] = glm::scale(m_attractorModelMatrices[i], m_attractors[i].halfExtents);
	}

	for (auto& pair : m_grid) {
		pair.second.clear();
	}

	GLCall(glBindBuffer(GL_ARRAY_BUFFER, m_boidInstanceVBO));
	GLCall(glBufferSubData(GL_ARRAY_BUFFER, 0, m_boidModelMatrices.size() * sizeof(glm::mat4), m_boidModelMatrices.data()));
	GLCall(glBindBuffer(GL_ARRAY_BUFFER, 0));

	GLCall(glBindBuffer(GL_ARRAY_BUFFER, m_obstacleInstanceVBO));
	GLCall(glBufferSubData(GL_ARRAY_BUFFER, 0, m_obstacleModelMatrices.size() * sizeof(glm::mat4), m_obstacleModelMatrices.data()));
	GLCall(glBindBuffer(GL_ARRAY_BUFFER, 0));

	GLCall(glBindBuffer(GL_ARRAY_BUFFER, m_attractorInstanceVBO));
	GLCall(glBufferSubData(GL_ARRAY_BUFFER, 0, m_attractorModelMatrices.size() * sizeof(glm::mat4), m_attractorModelMatrices.data()));
	GLCall(glBindBuffer(GL_ARRAY_BUFFER, 0));
}

void Application::draw() {
	glm::mat4 projection = glm::perspective(
		glm::radians(m_camera.getZoom()),
		(float)m_width / (float)m_height,
		0.1f,
		100.0f
	);

	m_groundShader.bind();
	m_groundShader.setUniform4f("u_Color", 0.22f, 0.55f, 0.20f, 1.0f);
	m_groundShader.setUniform3f("u_LightPos", 10.0f, 10.0f, 10.0f);
	m_groundShader.setUniformMat4f("u_Projection", projection);
	m_groundShader.setUniformMat4f("u_View", m_camera.getViewMatrix());
	m_groundShader.setUniformMat4f("u_Model", m_groundModelMatrix);
	m_renderer.draw(m_groundVA, m_groundIB, m_groundShader);

	if (!m_obstacles.empty()) {
		m_obstacleShader.bind();
		m_obstacleShader.setUniform4f("u_Color", 0.35f, 0.28f, 0.18f, 1.0f);
		m_obstacleShader.setUniform3f("u_LightPos", 10.0f, 10.0f, 10.0f);
		m_obstacleShader.setUniformMat4f("u_Projection", projection);
		m_obstacleShader.setUniformMat4f("u_View", m_camera.getViewMatrix());
		m_renderer.drawInstanced(m_obstacleVA, m_obstacleIB, m_obstacleShader, static_cast<unsigned int>(m_obstacles.size()));
	}

	if (!m_attractors.empty()) {
		m_attractorShader.bind();
		m_attractorShader.setUniform4f("u_Color", 0.12f, 0.50f, 0.86f, 1.0f);
		m_attractorShader.setUniform3f("u_LightPos", 10.0f, 10.0f, 10.0f);
		m_attractorShader.setUniformMat4f("u_Projection", projection);
		m_attractorShader.setUniformMat4f("u_View", m_camera.getViewMatrix());
		m_renderer.drawInstanced(m_attractorVA, m_attractorIB, m_attractorShader, static_cast<unsigned int>(m_attractors.size()));
	}

	m_boidShader.bind();
	m_boidShader.setUniform4f("u_Color", 0.15f, 0.15f, 0.15f, 1.0f);
	m_boidShader.setUniform3f("u_LightPos", 10.0f, 10.0f, 10.0f);
	m_boidShader.setUniformMat4f("u_Projection", projection);
	m_boidShader.setUniformMat4f("u_View", m_camera.getViewMatrix());

	m_renderer.drawInstanced(m_boidVA, m_boidIB, m_boidShader, static_cast<unsigned int>(m_boids.size()));
	
	{
		m_cubeMapShader.bind();
		m_cubeMapShader.setUniformMat4f("u_Projection", projection);
		m_cubeMapShader.setUniformMat4f("u_View", glm::mat4(glm::mat3(m_camera.getViewMatrix())));
		m_renderer.drawCubeMap(m_cubeMap, m_cubeMapShader);
	}

	ImGui::Begin("Boid Simulation");

	float fps = m_deltaTime > 0.00001f ? 1.0f / m_deltaTime : 0.0f;
	ImGui::Text("Frame time: %.3f ms/frame (%.1f FPS)\n\n", m_deltaTime * 1000, fps);
	ImGui::Text("Boids: %d", static_cast<int>(m_boids.size()));
	ImGui::Text("Rules: Separation / Alignment / Cohesion (Reynolds '87)");
	ImGui::Text("Simulation: %s (P)", m_simulationPaused ? "Paused" : "Running");

	ImGui::Text("Click (c) to move camera (WSAD/Space/Shift/Mouse\n");
	ImGui::Text("Click (f) to toggle fullscreen\n");
	ImGui::Text("Click (p) to pause/resume simulation\n");

	ImGui::SeparatorText("Flock Controls");
	ImGui::Text("Tune the local flocking rules and neighborhood size.");
	ImGui::SliderFloat("Separation", &m_separationWeight, 0.0f, 5.0f, "%.2f");
	ImGui::SliderFloat("Alignment", &m_alignmentWeight, 0.0f, 5.0f, "%.2f");
	ImGui::SliderFloat("Cohesion", &m_cohesionWeight, 0.0f, 5.0f, "%.2f");
	ImGui::SliderFloat("Attractor Force", &m_attractorForce, 0.0f, 10.0f, "%.2f");
	ImGui::SliderFloat("Visual Range", &m_neighborRadius, 1.0f, 25.0f, "%.1f");

	m_separationRadius = std::min(m_separationRadius, m_neighborRadius);

	ImGui::End();
}

void Application::toggleFullscreen() {
	m_fullScreen = !m_fullScreen;

	if (m_fullScreen) {
		glfwGetWindowPos(m_window, &m_windowPosX, &m_windowPosY);

		GLFWmonitor* monitor = glfwGetPrimaryMonitor();
		const GLFWvidmode* mode = glfwGetVideoMode(monitor);

		m_width = mode->width;
		m_height = mode->height;

		glfwSetWindowMonitor(
			m_window,
			monitor,
			0, 0,
			m_width,
			m_height,
			mode->refreshRate
		);
	}
	else {
		m_width = m_originalWidth;
		m_height = m_originalHeight;

		glfwSetWindowMonitor(
			m_window,
			nullptr,
			m_windowPosX,
			m_windowPosY,
			m_width,
			m_height,
			0
		);
	}
	glViewport(0, 0, m_width, m_height);
}
