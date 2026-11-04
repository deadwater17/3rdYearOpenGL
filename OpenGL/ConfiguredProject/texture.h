#ifndef TEXTURE_H
#define TEXTURE_H

#include <glad.h>
#include <stb_image.h>

#include "shader.h"

class Texture
{
public:
	GLuint id;
	GLenum type;
	GLuint unit;
	Texture(const std::string& _path, GLenum texType, GLuint slot, GLenum format, GLenum pixelType);

	void texUnit(Shader& shader, const char* uniform, GLuint unit);
	void Bind();
	void Unbind();
	void Delete();
};
#endif