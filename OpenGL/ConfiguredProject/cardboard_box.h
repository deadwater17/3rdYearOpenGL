#pragma once

#include <memory>
#include <string>

#include "shader.h"
#include "model.h"
#include "texture.h"
#include "camera.h"

class CardboardBox
{
public:
	CardboardBox(const std::string& modelPath, const std::string& diffusePath, const std::string& specularPath);
	~CardboardBox();

	void setPosition(const glm::vec3& p) { m_position = p; }
	void setRotation(const glm::vec3& degrees) { m_rotation = degrees; }
	void setScale(const glm::vec3& s) { m_scale = s; }

	void draw(Shader& shader, Camera& camera);

private:
	glm::vec3 m_position;
	glm::vec3 m_rotation;     
	glm::vec3 m_scale;
	Model m_model;
	Texture m_diffuse;
	Texture m_specular;
};