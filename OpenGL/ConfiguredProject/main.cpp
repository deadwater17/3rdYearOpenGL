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
#include "shadow_map.h" 
#include "ibl.h"

#include "camera.h"
#include "table.h"
#include "car.h"
#include "skybox.h"
#include "floor.h"
#include "shelf.h"
#include "light.h"
#include "garage.h"
#include "cardboard_box.h"
#include "toolChest.h"
#include "mirror.h"
#include "garageWorkbench.h"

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

	glfwSwapInterval(0);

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

	// Editable Variables
	float ambientStrength = 0.05f;

	// Shader Initialisation
	Shader blinnPhongShader("default.vert", "Blinn_Phong.frag");
	Shader disneyShader("default.vert", "Disney_Principled.frag");
	Shader cookTorranceShader("default.vert", "Cook_Torrance.frag");
	Shader shadowDepthShader("shadow_depth.vert", "shadow_depth.frag");
	Shader sceneCaptureShader("default.vert", "scene.frag");

	ShadowMap shadowMap;

	Shader* shaderPrograms[] =
	{
		&blinnPhongShader,
		&disneyShader,
		&cookTorranceShader
	};

	const char* shaderNames[] =
	{
		"Blinn-Phong",
		"Disney Principled",
		"Cook-Torrance"
	};

	int activeShader = -1;

	// Sun settings
	float sunHeight = performanceMonitor.GetLightHeight();

	// Virtual sun position, outside the garage
	glm::vec3 sunPosition(0.0f, sunHeight, 7.5f);

	// Point inside the garage that the sunlight travels towards
	glm::vec3 sunTarget(0.0f, 0.5f, 0.0f);

	// Direction in which sunlight travels
	glm::vec3 lightDirection = glm::normalize(sunTarget - sunPosition);

	glm::vec3 ambientLight(ambientStrength);

	Light light(sunPosition, glm::vec4(1.0f));

	// Directional shadow projection
	const float shadowNearPlane = 0.1f;
	const float shadowFarPlane = 30.0f;

	// Orthographic projection covers the garage scene
	glm::mat4 shadowProjection = glm::ortho(
		-6.0f, 6.0f,
		-6.0f, 6.0f,
		shadowNearPlane,
		shadowFarPlane
	);

	glm::mat4 lightSpaceMatrix(1.0f);

	auto setFrameUniforms = [&](Shader& s)
	{
		s.Activate();

		light.applyTo(s);

		glUniform3fv(glGetUniformLocation(s.id, "lightDirection"), 1, glm::value_ptr(lightDirection));

		auto loc = [&](const char* n)
			{
				return glGetUniformLocation(s.id, n);
			};

		glUniform1f(loc("lightIntensity"), 2.0f);
		glUniformMatrix4fv(glGetUniformLocation(s.id, "lightSpaceMatrix"), 1, GL_FALSE,	glm::value_ptr(lightSpaceMatrix));

		glUniform1i(glGetUniformLocation(s.id, "shadowMap"),5);

		glUniform3f(loc("ambientColor"), ambientLight.x, ambientLight.y, ambientLight.z);

		glUniform1i(loc("hasDiffuseTexture"), 1);

		glUniform1f(loc("exposure"), 1.0f);
		glUniform1i(loc("useTexture"), 1);
		glUniform3f(loc("baseColor"), 0.8f, 0.8f, 0.8f);
		glUniform1f(loc("specStrength"), 0.5f);
		glUniform1f(loc("specular"), 0.5f);

		glUniform1f(loc("roughness"), 0.8f);
		glUniform1f(loc("metallic"), 0.0f);
		glUniform1f(loc("clearcoat"), 0.0f);
		glUniform1f(loc("clearcoatGloss"), 1.0f);
		glUniform1i(loc("blinnNormalised"), 1);
		glUniform1i(loc("linearOutput"), 0);

	};

	Table table("resource/models/table.obj", "resource/png/WoodSeemles.jpg", "resource/png/WoodSeemles.jpg");

	// Creates camera object
	Camera camera(width, height, 
		glm::vec3(0.104777f, 1.2463f, 5.43243f),
		glm::vec3(0.0108687f, -0.0840173f, -0.996388f));

	Skybox skybox("resource/hdr/autumn_sky.hdr");

	IBL ibl;
	ibl.buildSky(skybox.getCubemap());
	int iblMode = 2, activeMode = -1;
	float probeHeight = -1000.0f;
	const char* iblNames[] = { "IBL off", "Sky IBL", "Probe IBL" };

	Floor floor("resource/png/garage_floor_arm_2k.png",
		"resource/png/garage_floor_diff_2k.png",
		"resource/png/garage_floor_nor_gl_2k.png",
		glm::vec3(0.0f, 0.0f, 0.0f), 4.5f, 6.0f);


	Garage garage(
	{ "resource/png/red_brick_03_diff_2k.png", "resource/png/red_brick_03_arm_2k.png", "resource/png/red_brick_03_nor_gl_2k.png"},
	{ "resource/png/grey_plaster_02_diff_2k.png", "resource/png/grey_plaster_02_arm_2k.png", "resource/png/grey_plaster_02_nor_gl_2k.png"},
	{ "resource/png/wooden_garage_door_diff_2k.png", "resource/png/wooden_garage_door_arm_2k.png", "resource/png/wooden_garage_door_nor_gl_2k.png"}
	);


	Car car("resource/models/r8.obj", 
		"resource/mtl/r8.mtl", 
		"resource/png/r8_Aluminum.jpg", 
		"resource/png/r8_grille.jpg", 
		"resource/png/r8_trim.jpg",
		glm::vec3(-1.0f, 0.0f, -0.5f));

	Shelf shelf("resource/models/shelf.obj", 
		"resource/png/shelf_wood.jpg", 
		"resource/png/shelf_wood.jpg");

	CardboardBox cbb("resource/models/CardboardBoxClosed.obj", 
		"resource/png/CardboardBoxClosedAlbedo.png", 
		"resource/png/CardboardBoxClosedRough.png");

	ToolChest toolChest("resource/models/rolling-tool-chest.obj",
		"resource/mtl/rolling-tool-chest.mtl",
		glm::vec3(1.0f, 0.0f, -2.5f)
	);

	Mirror mirror("resource/models/round-wall-mirror.obj",
		"resource/mtl/round-wall-mirror.mtl",
		glm::vec3(1.8f, 1.25f, -2.25f)
	);

	GarageWorkbench garageWB("resource/models/garage-workbench.obj",
		"resource/mtl/garage-workbench.mtl",
		"resource/png/garage-workbench-peg.jpg",
		"resource/png/garage-workbench-top.jpg",
		"resource/png/garage-workbench-top_normal.jpg",
		glm::vec3(1.9f, 0.0f, -0.25f)
	);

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
		
		const int selected = performanceMonitor.GetSelectedShaderIndex();
		Shader& shaderProgram = *shaderPrograms[selected];

		for (int k = 0; k < 3; k++)
			if (glfwGetKey(window, GLFW_KEY_1 + k) == GLFW_PRESS) 
				iblMode = k;

		const bool shaderChanged = selected != activeShader;

		if (shaderChanged || iblMode != activeMode)
		{
			activeShader = selected;
			activeMode = iblMode;
			std::string label = std::string(shaderNames[selected]) + " | " + iblNames[iblMode];
			performanceData.SetLightingModel(label);
			std::cout << label << std::endl;
		}

		// Update virtual sun position
		sunHeight = performanceMonitor.GetLightHeight();

		sunPosition = glm::vec3(0.0f, sunHeight, 7.5f);

		// Update sunlight direction towards the garage
		lightDirection = glm::normalize(sunTarget - sunPosition);

		// Update Light object for temporary compatibility
		light.setPosition(sunPosition);

		// Save the normal camera matrix
		glm::mat4 originalCameraMatrix = camera.cameraMatrix;

		// Calculate directional light-space matrix
		glm::mat4 lightView = glm::lookAt(
			sunPosition,
			sunTarget,
			glm::vec3(0.0f, 1.0f, 0.0f)
		);

		lightSpaceMatrix = shadowProjection * lightView;

		// Activate shadow depth shader
		shadowDepthShader.Activate();

		// Render into the directional shadow map
		shadowMap.BindForWriting();

		glViewport(
			0,
			0,
			ShadowMap::SHADOW_WIDTH,
			ShadowMap::SHADOW_HEIGHT
		);

		glClear(GL_DEPTH_BUFFER_BIT);

		// Use the sun's camera matrix
		camera.cameraMatrix = lightSpaceMatrix;

		// Render scene geometry from the sun's perspective
		garage.draw(shadowDepthShader, camera);
		floor.draw(shadowDepthShader, camera);
		car.draw(shadowDepthShader, camera);
		toolChest.draw(shadowDepthShader, camera);
		mirror.draw(shadowDepthShader, camera);
		garageWB.draw(shadowDepthShader, camera);

		// Restore normal framebuffer and camera
		shadowMap.Unbind();

		camera.cameraMatrix = originalCameraMatrix;

		glViewport(0, 0, width, height);

		// Bind directional shadow map for normal rendering
		shadowMap.BindForReading(5);

		if (std::abs(sunPosition.y - probeHeight) > 0.25f)
		{
			probeHeight = sunPosition.y;

			const glm::vec3 savedPos = camera.Position;
			const glm::vec3 probePos(0.3f, 1.1f, 0.3f);

			camera.Position = probePos;

			ibl.buildProbe(probePos,
				[&](const glm::mat4& view, const glm::mat4& proj)
				{
					camera.cameraMatrix = proj * view;

					// Capture the skybox in linear HDR.
					skybox.draw(view, proj, true);

					setFrameUniforms(sceneCaptureShader);

					// Draw using the same neutral shader every time.
					garage.draw(sceneCaptureShader, camera);
					floor.draw(sceneCaptureShader, camera);
					car.draw(sceneCaptureShader, camera);
					toolChest.draw(sceneCaptureShader, camera);
					garageWB.draw(sceneCaptureShader, camera);
				}
			);

			camera.Position = savedPos;
			camera.cameraMatrix = originalCameraMatrix;
		}


		setFrameUniforms(shaderProgram);    

		ibl.bind( shaderProgram, iblMode, selected == 0);
		
		skybox.draw(camera.view, camera.projection, true);
		
		light.draw(camera);

		//glActiveTexture(GL_TEXTURE6);
		//glBindTexture(GL_TEXTURE_CUBE_MAP, skybox.getCubemap());
		//glActiveTexture(GL_TEXTURE0);

		garage.draw(shaderProgram, camera);

		floor.draw(shaderProgram, camera);
		
		car.draw(shaderProgram, camera);

		toolChest.draw(shaderProgram, camera);

		mirror.draw(shaderProgram, camera);

		garageWB.draw(shaderProgram, camera);

		// Debug Code
		if (glfwGetKey(window, GLFW_KEY_I) == GLFW_PRESS)
		{
			std::cout << "Camera: " << camera.Position.x << ", " << camera.Position.y << ", " << camera.Position.z << std::endl;
			std::cout << "View: " << camera.Orientation.x << ", " << camera.Orientation.y << ", " << camera.Orientation.z << std::endl;
		}

		frameTimer.Stop();
		fpsCounter.Update();

		gpuUtil.Update();

		const double fps = fpsCounter.GetFPS();
		const double frameMs = fps > 0.0 ? 1000.0 / fps : 0.0;

		performanceData.RecordFrame(fps, frameMs, gpuUtil);//fpsCounter.GetFPS(), frameTimer.GetFrameTime(), gpuUtil);
		performanceMonitor.Render(fps, frameMs, gpuUtil);//fpsCounter.GetFPS(), frameTimer.GetFrameTime(), gpuUtil);

		// Display the main scene
		glfwSwapBuffers(window);
		// Process window events
		glfwPollEvents();

	}

	performanceData.StopRecording();
	//shaderProgram.~Shader();
	//lightShader.~Shader();
	performanceMonitor.Shutdown();
	shadowMap.~ShadowMap();
	glfwDestroyWindow(window);
	glfwTerminate();
	return 0;
}
