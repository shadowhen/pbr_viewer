#define STB_IMAGE_IMPLEMENTATION

#include <iostream>
#include <fstream>
#include <filesystem>
#include <vector>

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <nfd.hpp>

#include <glm/glm.hpp>
#include <glm/ext.hpp>

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include "pbr_viewer.h"

struct Viewport
{
	int width;
	int height;

	float aspect() const
	{
		return static_cast<float>(width) / height;
	}

} viewport{ 800, 600 };

struct Viewer
{
	ModelSystem models;

	std::vector<Shader> shaders;
	std::vector<Entity> entities;

	bool enableSkybox = true;
	Shader skyboxShader;
	GLuint skyboxTex;

	Renderer renderer;

	double deltaTime;

} viewer{};

// camera
Camera camera(glm::vec3(0.0f, 0.0f, 3.0f));
float lastX;
float lastY;
bool firstMouse = true;
bool mouseCaptured = false;

GLuint cameraUniformBuffer;

// window
GLFWwindow* window = nullptr;
bool debugMenuEnabled;
bool debugMenuKeyPressed = false;

// Framebuffer
Framebuffer framebuffer;

void glfwFramebufferSizeCallback(GLFWwindow* window, int width, int height)
{
	viewport.width = width;
	viewport.height = height;
	glViewport(0, 0, width, height);

	// resize framebuffer to match viewport size
	framebuffer.resize(width, height);
}

void glfwErrorCallback(int error_code, const char* description)
{
	std::cerr << description << '\n';
}

void glfwMouseCallback(GLFWwindow* window, double xPosIn, double yPosIn)
{
	if (!mouseCaptured)
		return;

	float xpos = static_cast<float>(xPosIn);
	float ypos = static_cast<float>(yPosIn);

	if (firstMouse)
	{
		lastX = xpos;
		lastY = ypos;
		firstMouse = false;
	}

	float xoffset = xpos - lastX;
	float yoffset = lastY - ypos;

	lastX = xpos;
	lastY = ypos;

	camera.processMouseMovement(xoffset, yoffset);
}

void processInput(GLFWwindow* window, Camera& camera, float deltaTime)
{
	ImGuiIO& io = ImGui::GetIO();

	if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
		camera.processKeyboard(CameraMovement::FORWARD, deltaTime);
	if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
		camera.processKeyboard(CameraMovement::BACKWARD, deltaTime);
	if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
		camera.processKeyboard(CameraMovement::LEFT, deltaTime);
	if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
		camera.processKeyboard(CameraMovement::RIGHT, deltaTime);

	const auto& debugMenuKey = GLFW_KEY_F1;
	if (glfwGetKey(window, debugMenuKey) == GLFW_PRESS && !debugMenuKeyPressed)
	{
		debugMenuKeyPressed = true;
		debugMenuEnabled = !debugMenuEnabled;
	}
	else if (glfwGetKey(window, debugMenuKey) == GLFW_RELEASE && debugMenuKeyPressed)
	{
		debugMenuKeyPressed = false;
	}

	if (!io.WantCaptureMouse)
	{
		// toggle dragging using the mouse button
		const auto mouseButtonLeft = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT);
		if (!mouseCaptured && mouseButtonLeft == GLFW_PRESS)
		{
			mouseCaptured = true;
			firstMouse = true;
		}
		else
		{
			mouseCaptured = mouseButtonLeft == GLFW_PRESS;
		}
		glfwSetInputMode(window, GLFW_CURSOR, mouseCaptured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
	}
}

void loadModel(const std::filesystem::path& path)
{
	unsigned int modelId = viewer.models.loadModel(path);
	viewer.entities.push_back({
		.model = modelId
	});
}

void clearModels()
{
	viewer.entities.clear();
	viewer.models.clearAll();
}

void init()
{
	// setup error callback for GLFW
	glfwSetErrorCallback(glfwErrorCallback);

	// initialize and configure GLFW
	if (!glfwInit())
	{
		throw std::runtime_error("Failed to initialize GLFW");
	}

	// initialize NFD
	if (NFD::Init() != NFD_OKAY) 
	{
		throw std::runtime_error("Failed to initialize NFD");
	}

	// define OpenGL version for GLFW window
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	window = glfwCreateWindow(viewport.width, viewport.height, "PBR Renderer", nullptr, nullptr);
	if (window == nullptr)
	{
		throw std::runtime_error("Failed to create GLFW window");
	}

	glfwMakeContextCurrent(window);

	// set window callbacks
	glfwSetFramebufferSizeCallback(window, glfwFramebufferSizeCallback);
	glfwSetCursorPosCallback(window, glfwMouseCallback);

	glfwSetInputMode(window, GLFW_CURSOR, mouseCaptured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);

	// load OpenGL functions
	if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)))
	{
		throw std::runtime_error("Failed to initalize GLAD");
	}

	glEnable(GL_CULL_FACE);

	// setup viewer
	viewer.renderer.init();

	// setup imgui
	ImGui::CreateContext();
	ImGui_ImplGlfw_InitForOpenGL(window, true);
	ImGui_ImplOpenGL3_Init();

	// shaders
	viewer.shaders.emplace_back("resources/pbr.vert", "resources/pbr.frag");
	viewer.shaders.emplace_back("resources/screen.vert", "resources/screen.frag");
	Shader& lightingShader = viewer.shaders[0];

	// lighting setup
	lightingShader.use();

	lightingShader.setVec4("lights[0].position", 0.0f, 1.0f, 0.0f, 1.0f);
	lightingShader.setVec3("lights[0].color", 23.0f, 22.2f, 33.3f);
	lightingShader.setBool("lights[0].enabled", true);

	lightingShader.setVec3("ambientColor", 0.0f, 0.0f, 0.0f);

	// uniform buffer setup for camera
	glCreateBuffers(1, &cameraUniformBuffer);
	glNamedBufferData(cameraUniformBuffer, sizeof(glm::mat4) * 2, nullptr, GL_DYNAMIC_DRAW);
	glBindBufferBase(GL_UNIFORM_BUFFER, 0, cameraUniformBuffer);

	for (auto& shader : viewer.shaders)
	{
		shader.setUniformBlockBinding("Matrices", 0);
	}

	// framebuffer setup
	framebuffer.init(viewport.width, viewport.height);

	// load skybox
	viewer.skyboxShader = Shader{ "resources/skybox.vert", "resources/skybox.frag" };
	viewer.skyboxTex = load_cubemap_from_files({
		"resources/skybox/right.jpg",
		"resources/skybox/left.jpg",
		"resources/skybox/top.jpg",
		"resources/skybox/bottom.jpg",
		"resources/skybox/front.jpg",
		"resources/skybox/back.jpg"
	});
}

void cleanup()
{
	glDeleteTextures(1, &viewer.skyboxTex);
	clearModels();

	framebuffer.cleanup();

	// cleanup imgui
	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext();

	// cleanup native file dialog
	NFD::Quit();

	viewer.renderer.cleanup();

	// cleanup glfw
	glfwDestroyWindow(window);
	glfwTerminate();
}

void run()
{
	init();
	double lastTime = 0.0;
	while (!glfwWindowShouldClose(window))
	{
		// update delta time
		viewer.deltaTime = glfwGetTime() - lastTime;
		lastTime = glfwGetTime();
		double& deltaTime = viewer.deltaTime;

		// glfw: poll events and swap buffers
		// ----------------------------------
		processInput(window, camera, deltaTime);
		glfwPollEvents();
		
		// draw
		// ------------------------
		framebuffer.bind();
		glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
		glEnable(GL_DEPTH_TEST);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		// view/projection matrices
		// ------------------------
		glm::mat4 projection = glm::perspective(
			glm::radians(camera.zoom), 
			viewport.aspect(),
			0.1f, 
			100.0f);
		glm::mat4 view = camera.viewMatrix();
		
		glNamedBufferSubData(cameraUniformBuffer, 0, sizeof(glm::mat4), glm::value_ptr(projection));
		glNamedBufferSubData(cameraUniformBuffer, sizeof(glm::mat4), sizeof(glm::mat4), glm::value_ptr(view));

		// entities
		// ------------------------
		for (Entity& entity : viewer.entities)
		{
			glm::mat4 modelMat = glm::mat4(1.0f);

			const auto model = viewer.models.getModel(entity.model);
			Shader& shader = viewer.shaders[entity.shader];

			// perform transform operations on model matrix
			modelMat = glm::translate(modelMat, entity.position);
			modelMat = glm::mat4_cast(glm::quat(entity.rotation)) * modelMat;
			modelMat = glm::scale(modelMat, entity.scale);

			// tell OpenGL to use this shader for uniform updates
			shader.use();

			// update camera position for lighting
			shader.setVec3("viewPos", camera.position);

			// draw the model
			viewer.renderer.renderModel(shader, *model, modelMat);
		}

		// skybox
		// ------------------------
		if (viewer.enableSkybox)
		{
			glDepthFunc(GL_LEQUAL);
			viewer.skyboxShader.use();
			viewer.skyboxShader.setMat4("view", glm::mat4(glm::mat3(view)));
			viewer.renderer.renderSkybox(viewer.skyboxShader, viewer.skyboxTex);
			glDepthFunc(GL_LESS);
		}

		// second pass with default framebuffer
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
		glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT);

		Shader& screenShader = viewer.shaders[1];
		screenShader.use();
		glDisable(GL_DEPTH_TEST);
		viewer.renderer.renderScreen(screenShader, framebuffer.getColorTexture());

		ImGui_ImplOpenGL3_NewFrame();
		ImGui_ImplGlfw_NewFrame();

		ImGui::NewFrame();
		
		if (debugMenuEnabled)
		{
			// Load model
			if (ImGui::Button("Load model"))
			{
				NFD::UniquePath path;
				auto result = NFD::OpenDialog(path);
				if (result == nfdresult_t::NFD_OKAY)
				{
					loadModel(path.get());
				}
			}

			// Enable/disable skybox
			if (ImGui::Button(viewer.enableSkybox ? "Skybox ON" : "Skybox OFF"))
			{
				viewer.enableSkybox = !viewer.enableSkybox;
			}

			// Reset camera
			if (ImGui::Button("Reset camera"))
			{
				camera.position = glm::vec3(0, 0, 0);
			}

			// Clear all models
			if (ImGui::Button("Clear models"))
			{
				clearModels();
			}
		}
		ImGui::Render();
		
		ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

		glfwSwapBuffers(window);
	}

	cleanup();
}

int main()
{
	try
	{
		run();
	}
	catch (std::exception& e)
	{
		std::cerr << e.what() << '\n';
		return -1;
	}

	return 0;
}