#include <iostream>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <stb_image.h>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "glm/glm.hpp"

#include "Mesh.h"
#include "VBO.h"
#include "VAO.h"
#include "EBO.h"
#include "shader.h"
#include "texture.h"

#include "camera.h"
#include "table.h"
#include "car.h"
#include "skybox.h"
#include "floor.h"
#include "shelf.h"
#include "light.h"
#include "garage.h"
#include "cardboard_box.h"

#include "performance_monitor.h"
#include "performance_data.h"

#include "frame_timer.h"
#include "FPS_counter.h"

#define _SILENCE_EXPERIMENTAL_FILESYSTEM_DEPRECATION_WARNING

#include<experimental/filesystem>
namespace fs = std::experimental::filesystem;

const unsigned int width = 800;
const unsigned int height = 800;

// Vertices and Indices for triple triangle
// Vertices coordinates
GLfloat vertices[] =
{
	-0.5f, -0.5f * float(sqrt(3)) / 3,		0.0f,	0.8f, 0.3f, 0.2f,	// Lower left corner
	0.5f, -0.5f * float(sqrt(3)) / 3, 		0.0f,	0.8f, 0.3f, 0.2f,	// Lower right corner
	0.0f, 0.5f * float(sqrt(3)) * 2 / 3, 	0.0f,	1.0f, 0.6f, 0.32f,	// Upper corner
	-0.5f / 2, 0.5f * float(sqrt(3)) / 6, 	0.0f,	0.9f, 0.45f, 0.17f,	// Inner left
	0.5f / 2, 0.5f * float(sqrt(3)) / 6, 	0.0f,	0.9f, 0.45f, 0.17f,	// Inner right
	0.0f, -0.5f * float(sqrt(3)) / 3, 		0.0f,	0.8f, 0.3f, 0.02f	// Inner down
};

GLuint indices[] =
{
	0,3,5,	// lower left
	3,2,4,	// lower right
	5,4,1	// upper triangle
};

// Vertices and Indices for 2D Textures
GLfloat vertices1[] =
{
	-0.5f, -0.5f, 0.0f,		1.0f, 0.0f, 0.0f,	0.0f, 0.0f,		// 0
	-0.5f, 0.5f, 0.0f,		0.0f, 1.0f, 0.0f,	0.0f, 1.0f,		// 1
	0.5f, 0.5f, 0.0f,		0.0f, 0.0f, 1.0f,	1.0f, 1.0f,		// 2
	0.5f, -0.5f, 0.0f,		1.0f, 1.0f, 1.0f,	1.0f, 0.0f		// 3
};

GLuint indices1[] =
{
	0,2,1,	// Upper triangle
	0,3,2	// Lower Triangle
};

// Vertices and Indices for 3D
GLfloat vertices2[] =
{
	// Coordinates				// Colors			// TexCoord			// Normals
	-0.5f, 0.0f,  0.5f,     0.83f, 0.70f, 0.44f, 	 0.0f, 0.0f,      0.0f, -1.0f, 0.0f, // Bottom side
	-0.5f, 0.0f, -0.5f,     0.83f, 0.70f, 0.44f,	 0.0f, 5.0f,      0.0f, -1.0f, 0.0f, // Bottom side
	 0.5f, 0.0f, -0.5f,     0.83f, 0.70f, 0.44f,	 5.0f, 5.0f,      0.0f, -1.0f, 0.0f, // Bottom side
	 0.5f, 0.0f,  0.5f,     0.83f, 0.70f, 0.44f,	 5.0f, 0.0f,      0.0f, -1.0f, 0.0f, // Bottom side

	-0.5f, 0.0f,  0.5f,     0.83f, 0.70f, 0.44f, 	 0.0f, 0.0f,     -0.8f, 0.5f,  0.0f, // Left Side
	-0.5f, 0.0f, -0.5f,     0.83f, 0.70f, 0.44f,	 5.0f, 0.0f,     -0.8f, 0.5f,  0.0f, // Left Side
	 0.0f, 0.8f,  0.0f,     0.92f, 0.86f, 0.76f,	 2.5f, 5.0f,     -0.8f, 0.5f,  0.0f, // Left Side

	-0.5f, 0.0f, -0.5f,     0.83f, 0.70f, 0.44f,	 5.0f, 0.0f,      0.0f, 0.5f, -0.8f, // Non-facing side
	 0.5f, 0.0f, -0.5f,     0.83f, 0.70f, 0.44f,	 0.0f, 0.0f,      0.0f, 0.5f, -0.8f, // Non-facing side
	 0.0f, 0.8f,  0.0f,     0.92f, 0.86f, 0.76f,	 2.5f, 5.0f,      0.0f, 0.5f, -0.8f, // Non-facing side

	 0.5f, 0.0f, -0.5f,     0.83f, 0.70f, 0.44f,	 0.0f, 0.0f,      0.8f, 0.5f,  0.0f, // Right side
	 0.5f, 0.0f,  0.5f,     0.83f, 0.70f, 0.44f,	 5.0f, 0.0f,      0.8f, 0.5f,  0.0f, // Right side
	 0.0f, 0.8f,  0.0f,     0.92f, 0.86f, 0.76f,	 2.5f, 5.0f,      0.8f, 0.5f,  0.0f, // Right side

	 0.5f, 0.0f,  0.5f,     0.83f, 0.70f, 0.44f,	 5.0f, 0.0f,      0.0f, 0.5f,  0.8f, // Facing side
	-0.5f, 0.0f,  0.5f,     0.83f, 0.70f, 0.44f, 	 0.0f, 0.0f,      0.0f, 0.5f,  0.8f, // Facing side
	 0.0f, 0.8f,  0.0f,     0.92f, 0.86f, 0.76f,	 2.5f, 5.0f,      0.0f, 0.5f,  0.8f  // Facing side
};

GLuint indices2[] =
{
	0, 1, 2, // Bottom side
	0, 2, 3, // Bottom side
	4, 6, 5, // Left side
	7, 9, 8, // Non-facing side
	10, 12, 11, // Right side
	13, 15, 14 // Facing side
};

// Vertices and Indices for Specular Maps
Vertex vertices3[] =
{ //               COORDINATES           /            COLORS          /           NORMALS         /       TEXTURE COORDINATES    //
	Vertex{glm::vec3(-1.0f, 0.0f,  1.0f), glm::vec3(0.0f, 1.0f, 0.0f), glm::vec3(1.0f, 1.0f, 1.0f), glm::vec2(0.0f, 0.0f)},
	Vertex{glm::vec3(-1.0f, 0.0f, -1.0f), glm::vec3(0.0f, 1.0f, 0.0f), glm::vec3(1.0f, 1.0f, 1.0f), glm::vec2(0.0f, 1.0f)},
	Vertex{glm::vec3(1.0f, 0.0f, -1.0f), glm::vec3(0.0f, 1.0f, 0.0f), glm::vec3(1.0f, 1.0f, 1.0f), glm::vec2(1.0f, 1.0f)},
	Vertex{glm::vec3(1.0f, 0.0f,  1.0f), glm::vec3(0.0f, 1.0f, 0.0f), glm::vec3(1.0f, 1.0f, 1.0f), glm::vec2(1.0f, 0.0f)}
};

// Indices for vertices order
GLuint indices3[] =
{
	0, 1, 2,
	0, 2, 3
};

Vertex lightVertices[] =
{ //     COORDINATES     //
	Vertex{glm::vec3(-0.1f, -0.1f,  0.1f)},
	Vertex{glm::vec3(-0.1f, -0.1f, -0.1f)},
	Vertex{glm::vec3(0.1f, -0.1f, -0.1f)},
	Vertex{glm::vec3(0.1f, -0.1f,  0.1f)},
	Vertex{glm::vec3(-0.1f,  0.1f,  0.1f)},
	Vertex{glm::vec3(-0.1f,  0.1f, -0.1f)},
	Vertex{glm::vec3(0.1f,  0.1f, -0.1f)},
	Vertex{glm::vec3(0.1f,  0.1f,  0.1f)}
};

GLuint lightIndices[] =
{
	0, 1, 2,
	0, 2, 3,
	0, 4, 7,
	0, 7, 3,
	3, 7, 6,
	3, 6, 2,
	2, 6, 5,
	2, 5, 1,
	1, 5, 4,
	1, 4, 0,
	4, 5, 6,
	4, 6, 7
};

int main()
{
	// Initialize GLFW
	glfwInit();

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 5);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	GLFWwindow* window = glfwCreateWindow(width, height, "window", NULL, NULL);
	// Error check if the window fails to create
	if (window == NULL)
	{
		std::cout << "Failed to create GLFW window" << std::endl;
		glfwTerminate();
		return -1;
	}

	glfwMakeContextCurrent(window);

	gladLoadGL();
	glViewport(0, 0, width, height);

	PerformanceMonitor performanceMonitor;

	if (!performanceMonitor.Initialise(window))
	{
		std::cout << "Failed to initialise Performance Monitor" << std::endl;

		glfwDestroyWindow(window);
		glfwTerminate();

		return -1;
	}

	const char* gpuVendor = reinterpret_cast<const char*>(glGetString(GL_VENDOR));
	const char* gpuRenderer = reinterpret_cast<const char*>(glGetString(GL_RENDERER));
	std::cout << "GPU Vendor: " << (gpuVendor ? gpuVendor : "Unknown") << std::endl;
	std::cout << "GPU Renderer: " << (gpuRenderer ? gpuRenderer : "Unknown") << std::endl;

	GPUMonitor gpuUtil;
	if (!gpuUtil.Initialise(gpuVendor, gpuRenderer))
		std::cout << "GPU monitoring unavailable: " << gpuUtil.GetStatus() << std::endl;
	else
		std::cout << "GPU monitoring connected to: " << gpuUtil.GetGPUName() << std::endl;


	// Shader Initialisation
	Shader defaultShader("default.vert", "default.frag");
	Shader blinnPhongShader("default.vert", "Blinn_Phong.frag");
	Shader disneyShader("default.vert", "Disney_Principled.frag");
	Shader cookTorranceShader("default.vert", "Cook_Torrance.frag");

	Shader* shaderPrograms[] =
	{
		&defaultShader,
		&blinnPhongShader,
		&disneyShader,
		&cookTorranceShader
	};

	int selectedShader = performanceMonitor.GetSelectedShaderIndex();

	Shader& shaderProgram = *shaderPrograms[selectedShader];

	shaderProgram.Activate();

	//Shader shaderProgram("default.vert", shader[1]);

	// Shader for light cube
	Light light(glm::vec3(0.5f, 0.5f, 0.5f), glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));

	glm::vec3 objectPos = glm::vec3(0.0f, 0.0f, 0.0f);
	glm::mat4 objectModel = glm::mat4(1.0f);
	objectModel = glm::translate(objectModel, objectPos);

	//shaderProgram.Activate(); // Can delete
	glUniformMatrix4fv(glGetUniformLocation(shaderProgram.id, "model"), 1, GL_FALSE, glm::value_ptr(objectModel));
	light.applyTo(shaderProgram);

	Table table("resource/models/table.obj", "resource/png/WoodSeemles.jpg", "resource/png/WoodSeemles.jpg");

	// Creates camera object
	Camera camera(width, height, glm::vec3(-3.0f,2.0f,-3.0f));

	Skybox skybox("resource/hdr/autumn_sky.hdr");

	Floor floor("resource/png/concrete_diffuse.png",
		"resource/png/concrete.png",
		glm::vec3(0.0f, 0.0f, 0.0f), 4.5f, 6.0f);

	Garage garage(
		{ "resource/png/garage_wall.png",    "resource/png/garage_wall_specular.png" },
		{ "resource/png/garage_ceiling.png", "resource/png/garage_ceiling_specular.png" },
		{ "resource/png/garage_door.png",    "resource/png/garage_door_specular.png" }
	);

	Car car("resource/models/r8.obj", 
		"resource/mtl/r8.mtl", 
		"resource/png/r8_Aluminum.jpg", 
		"resource/png/r8_grille.jpg", 
		"resource/png/r8_trim.jpg");

	Shelf shelf("resource/models/shelf.obj", 
		"resource/png/shelf_wood.jpg", 
		"resource/png/shelf_wood.jpg");

	CardboardBox cbb("resource/models/CardboardBoxClosed.obj", 
		"resource/png/CardboardBoxClosedAlbedo.png", 
		"resource/png/CardboardBoxClosedRough.png");

	// Debug for Version
	std::cout << glGetString(GL_VERSION) << std::endl;
	std::cout << glGetString(GL_SHADING_LANGUAGE_VERSION) << std::endl;

	// Analysis
	FrameTimer frameTimer;
	FPSCounter fpsCounter;
	PerformanceData performanceData;

	if (!performanceData.StartRecording(
		"performance_data.csv",
		"Default"))
	{
		std::cout << "Failed to create performance CSV" << std::endl;
	}

	// Enables the Depth Buffer
	glEnable(GL_DEPTH_TEST);

	// Main while loop
	while (!glfwWindowShouldClose(window) && !performanceMonitor.ShouldClose())
	{
		frameTimer.Start();
		// Specify the color of the background
		glClearColor(0.07f, 0.13f, 0.17f, 1.0f);
		// Clean the back buffer and depth buffer
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);


		// Handles camera inputs
		camera.Inputs(window);

		// Updates and exports the camera matrix to the Vertex Shader
		camera.updateMatrix(45.0f, 0.1f, 100.0f);

		shaderProgram.Activate();
		glUniformMatrix4fv(glGetUniformLocation(shaderProgram.id, "model"), 1, GL_FALSE, glm::value_ptr(objectModel));
		
		skybox.draw(camera.view, camera.projection);

		light.draw(camera);

		garage.draw(shaderProgram, camera);

		floor.draw(shaderProgram, camera);
		
		table.draw(shaderProgram, camera);

		car.draw(shaderProgram, camera);

		shelf.draw(shaderProgram, camera);
		
		cbb.draw(shaderProgram, camera);

		// Debug Code
		if (glfwGetKey(window, GLFW_KEY_I) == GLFW_PRESS)
		{
			std::cout << "Camera: " << camera.Position.x << ", " << camera.Position.y << ", " << camera.Position.z << std::endl;
			std::cout << "View: " << camera.Orientation.x << ", " << camera.Orientation.y << ", " << camera.Orientation.z << std::endl;
		}

		frameTimer.Stop();
		fpsCounter.Update();

		gpuUtil.Update();

		performanceData.RecordFrame(fpsCounter.GetFPS(), frameTimer.GetFrameTime(), gpuUtil);

		performanceMonitor.Render(fpsCounter.GetFPS(), frameTimer.GetFrameTime(), gpuUtil);

		// Display the main scene
		glfwSwapBuffers(window);
		// Process window events
		glfwPollEvents();

	}

	performanceData.StopRecording();
	//shaderProgram.~Shader();
	//lightShader.~Shader();
	performanceMonitor.Shutdown();
	glfwDestroyWindow(window);
	glfwTerminate();
	return 0;
}
