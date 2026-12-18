#ifndef SKYBOX_H
#define SKYBOX_H

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <string>

#include "shader.h"

class Skybox
{
public:
	Skybox(const std::string& hdrPath);
	~Skybox();

	Skybox(const Skybox&) = delete;
	Skybox& operator=(const Skybox&) = delete;

	void draw(const glm::mat4& view, const glm::mat4& projection, bool linear = false);
	
	float exposure = 0.5f;

	GLuint getCubemap() const { return cubemap; }

private:
	GLuint LoadHDR(const std::string& path);
	GLuint ConvertToCubemap(GLuint equirectTexture, int size);

	// Lowercase names so they don't hide the Shader class
	Shader shader;
	GLuint vao;
	GLuint vbo;
	GLuint cubemap;
};

#endif