#include <iostream>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <stb_image.h>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "glm/glm.hpp"

#include "shader.h"
#include "texture.h"
#include "VBO.h"
#include "VAO.h"
#include "EBO.h"

/*
const GLchar* fragmentShaderSrc =
"uniform sampler2D u_Texture;       " \
"varying vec2 v_TexCoord;           " \
"uniform vec3 u_ViewPos;            " \
"uniform mat4 u_View;               " \
"                                   " \
"vec3 lightPos = vec3(10,10,10);    " \
"vec3 diffuseColor = vec3(1,1,1);   " \
"vec3 specularColor = vec3 (1,1,1); " \
"                                   " \
"varying vec3 v_Normal;             " \
"varying vec3 v_FragPos;            " \
"								    " \
"void main()                        " \
"{                                  " \
"vec3 N = normalize(v_Normal);      " \
"vec3 lightDir = normalize(lightPos - v_FragPos);   " \
"float diff = max(dot(N, lightDir), 0.0);           " \
"vec3 diffuse = diffuseColor * diff;                " \
"                                                   " \
"vec3 viewDir = normalize(u_ViewPos - v_FragPos);   " \
"vec3 reflectDir = reflect(-lightDir,N);            " \
"float spec = pow (max(dot(viewDir, reflectDir), 0.0),32);" \
"vec3 specular = spec * specularColor;              " \
"                                                   " \
"vec4 viewPos = inverse(u_View) * vec4 (0,0,0,1);   " \
""\
"vec4 tex = texture2D (u_Texture, v_TexCoord);      " \
"vec3 lighting = diffuse + specular;                " \
"gl_FragColor = vec4(lighting,1)* tex;              " \
"}									";

const GLchar* vertexShaderSrc =
"attribute vec3 a_Position;             " \
"attribute vec2 a_TexCoord;             " \
"attribute vec3 a_Normal;               " \
"uniform mat4 u_Projection;             " \
"uniform mat4 u_Model;                  " \
"                                       " \
"varying vec3 v_FragPos;                " \
"varying vec3 v_Normal;                 " \
"varying vec2 v_TexCoord;               " \
"void main()                            " \
"{                                      " \
" gl_Position = u_Projection * u_Model * vec4(a_Position, 1.0); " \
"v_TexCoord = a_TexCoord;               " \
"                                       " \
"v_Normal = mat3(u_Model) * a_Normal;   " \
"v_FragPos = vec3(u_Model * vec4(a_Position, 1.0));" \
"}                                      ";
*/


const unsigned int width = 800;
const unsigned int height = 900;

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
	-0.5f, 0.0f,  0.5f,     0.83f, 0.70f, 0.44f,	0.0f, 0.0f,
	-0.5f, 0.0f, -0.5f,     0.83f, 0.70f, 0.44f,	5.0f, 0.0f,
	 0.5f, 0.0f, -0.5f,     0.83f, 0.70f, 0.44f,	0.0f, 0.0f,
	 0.5f, 0.0f,  0.5f,     0.83f, 0.70f, 0.44f,	5.0f, 0.0f,
	 0.0f, 0.8f,  0.0f,     0.92f, 0.86f, 0.76f,	2.5f, 5.0f
};

GLuint indices2[] =
{
	0, 1, 2,
	0, 2, 3,
	0, 1, 4,
	1, 2, 4,
	2, 3, 4,
	3, 0, 4
};


int main()
{
	glfwInit();

	// Tells GLFW what version of OpenGL should be used (3.3)
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	// creation of glfw window
	GLFWwindow* window = glfwCreateWindow(width, height, "OpenGL", NULL, NULL);
	if (window == NULL)
	{
		std::cout << "Failed to create GLFW window" << std::endl;
		glfwTerminate();
		return -1;
	}
	glfwMakeContextCurrent(window);

	gladLoadGL();
	glViewport(0,0, width, height);

	Shader shaderProgram("default.vert", "default.frag");

	VAO VAO1;
	VAO1.Bind();

	VBO VBO1(vertices2, sizeof(vertices2));
	EBO EBO1(indices2, sizeof(indices2));

	VAO1.LinkAttrib(VBO1, 0, 3, GL_FLOAT, 8 * sizeof(float), (void*)0);
	VAO1.LinkAttrib(VBO1, 1, 3, GL_FLOAT, 8 * sizeof(float), (void*)(3* sizeof(float)));
	VAO1.LinkAttrib(VBO1, 2, 2, GL_FLOAT, 8 * sizeof(float), (void*)(6 * sizeof(float)));

	VAO1.Unbind();
	VBO1.Unbind();
	EBO1.Unbind();

	GLuint uniID = glGetUniformLocation(shaderProgram.id, "scale");

	// Texture
	Texture bunny(("D:/Users/tjjju/OneDrive - Bournemouth University/3rd Year/Graphics and Computational Programming/OpenGL/OpenGL/ConfiguredProject/brick.png"), GL_TEXTURE_2D, GL_TEXTURE0, GL_RGBA, GL_UNSIGNED_BYTE);
	bunny.texUnit(shaderProgram, "tex0", 0);

	float rotation = 0.0f;
	double prevTime = glfwGetTime();

	glEnable(GL_DEPTH_TEST);

	// while loop keeps the window open until the user closes it
	while (!glfwWindowShouldClose(window))
	{
		glClearColor(0.07f, 0.13f, 0.17f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		// Setting shader program for OpenGL to sue
		shaderProgram.Activate();

		double crntTime = glfwGetTime();
		if (crntTime - prevTime >= 1 / 60)
		{
			rotation += 0.5f;
			prevTime = crntTime;
		}

		// Initializes matrices so they are not the null matrix
		glm::mat4 model = glm::mat4(1.0f);
		glm::mat4 view = glm::mat4(1.0f);
		glm::mat4 proj = glm::mat4(1.0f);

		// Assigns different transformations to each matrix
		model = glm::rotate(model, glm::radians(rotation), glm::vec3(0.0f, 1.0f, 0.0f));
		view = glm::translate(view, glm::vec3(0.0f, -0.5f, -2.0f));
		proj = glm::perspective(glm::radians(45.0f), (float)width / height, 0.1f, 100.0f);

		// Outputs the matrices into the Vertex Shader
		int modelLoc = glGetUniformLocation(shaderProgram.id, "model");
		glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
		int viewLoc = glGetUniformLocation(shaderProgram.id, "view");
		glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
		int projLoc = glGetUniformLocation(shaderProgram.id, "proj");
		glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(proj));

		// FLOAT changes the size of the triangle
		glUniform1f(uniID, 0.5f);
		bunny.Bind();

		// Bind VAO
		VAO1.Bind();
		// Draws
        glDrawElements(GL_TRIANGLES, sizeof(indices2) / sizeof(indices2[0]), GL_UNSIGNED_INT, 0);

		glfwSwapBuffers(window);

		glfwPollEvents();
	}
	
	VAO1.Delete();
	VBO1.Delete();
	EBO1.Delete();
	bunny.Delete();
	shaderProgram.~Shader();

	glfwDestroyWindow(window);
	glfwTerminate();
	return 0;
}
