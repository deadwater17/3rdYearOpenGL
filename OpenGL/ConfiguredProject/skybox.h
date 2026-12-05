#ifndef SKYBOX_H
#define SKYBOX_H

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <array>
#include <string>

#include "shader.h"

class Skybox
{
public:
	Skybox(const std::array<std::string, 6>& faces);
	~Skybox();

	Skybox(const Skybox&) = delete;
	Skybox& operator=(const Skybox&) = delete;

	void Draw(const glm::mat4& view, const glm::mat4& projection);

private:
	GLuint LoadCubemap(const std::array<std::string, 6>& faces);

	Shader Shader;
	GLuint VAO;
	GLuint VBO;
	GLuint Cubemap;
};

#endif