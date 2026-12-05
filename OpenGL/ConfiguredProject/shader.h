#ifndef SHADER_H
#define SHADER_H

#include<glad/glad.h>
#include<string>
#include<cstring>
#include<fstream>
#include<sstream>
#include<iostream>
#include<cerrno>

std::string get_file_contents(const char* filename);

class Shader
{
public:
	GLuint id;

	Shader(const char* vertexPath, const char* fragmentPath);
	~Shader();

	void Activate();

	//GLuint VertexShader();
	//GLuint FragmentShader();

private:
	void compileError(unsigned int shader, const char* type);
	void ShaderBuild(const char* vs, const char* fs);
};

#endif