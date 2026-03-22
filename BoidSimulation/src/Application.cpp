#include "Application.h"
#include "Renderer.h"

#include <iostream>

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
	, m_fullScreen(false)
	, m_cursorDisabled(false) {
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
	{
		m_boidVA = VertexArray();
		m_boidVB = VertexBuffer();
		m_boidIB = IndexBuffer();
		m_boidShader = Shader();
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

	m_camera.setPosition(glm::vec3(0.0f, 0.0f, 3.0f));

	m_cubeMap.initialize({
		"res/textures/cubemap/right.jpg",
		"res/textures/cubemap/left.jpg",
		"res/textures/cubemap/top.jpg",
		"res/textures/cubemap/bottom.jpg",
		"res/textures/cubemap/front.jpg",
		"res/textures/cubemap/back.jpg"
	});

	m_cubeMapShader.initialize("res/shaders/cubemap.shader");
}

void Application::update() {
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
	// TODO? spawn new boids with button
	// TODO: update all boids from m_boids
}

void Application::draw() {
	m_boidShader.bind();
	m_boidShader.setUniform4f("u_Color", 0.15f, 0.15f, 0.15f, 1.0f);
	m_boidShader.setUniform3f("u_LightPos", 10.0f, 10.0f, 10.0f);

	glm::mat4 projection = glm::perspective(
		glm::radians(m_camera.getZoom()),
		(float)m_width / (float)m_height,
		0.1f,
		100.0f
	);
	m_boidShader.setUniformMat4f("u_Projection", projection);
	m_boidShader.setUniformMat4f("u_View", m_camera.getViewMatrix());

	// Drawing all boids
	//for (const Boid& boid : m_boids) {
	//	glm::mat4 model = glm::scale(boid.getModelMatrix(), glm::vec3(0.3f, 0.3f, 0.3f));
	//	m_boidShader.setUniformMat4f("u_Model", model);
	//	m_renderer.draw(m_boidVA, m_boidIB, m_boidShader);
	//}

	// TEMP
	{
		glm::mat4 model = glm::scale(glm::mat4(1.0f), glm::vec3(0.3f, 0.3f, 0.3f));

		m_boidShader.setUniformMat4f("u_Model", model);

		m_renderer.draw(m_boidVA, m_boidIB, m_boidShader);
	}
	
	{
		m_cubeMapShader.bind();
		m_cubeMapShader.setUniformMat4f("u_Projection", projection);
		m_cubeMapShader.setUniformMat4f("u_View", glm::mat4(glm::mat3(m_camera.getViewMatrix())));
		m_renderer.drawCubeMap(m_cubeMap, m_cubeMapShader);
	}

	ImGui::Begin("Boid Simulation");

	ImGui::Text("Frame time: %.3f ms/frame (%.1f FPS)\n\n", m_deltaTime * 1000, 1.0f / m_deltaTime);

	ImGui::Text("Click (c) to move camera (WSAD/Space/Shift/Mouse\n");
	ImGui::Text("Click (f) to toggle fullscreen\n");

	// TODO: Controls for simulation params here

	ImGui::End();

	ImGui::ShowDemoWindow();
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
