#pragma once

#include <memory>
#include <string>
#include <vector>

#include "shader.h"
#include "model.h"
#include "texture.h"
#include "camera.h"

class Car
{
public:
	Car(const std::string& modelPath, const std::string& mtlPath,
		const std::string& aluminiumPath, const std::string& grillePath, const std::string& trimPath);
	~Car();

	void setPosition(const glm::vec3& p) { m_position = p; }
	void setRotation(const glm::vec3& degrees) { m_rotation = degrees; }
	void setScale(const glm::vec3& s) { m_scale = s; }

	void draw(Shader& shader, Camera& camera);

private:
	// Keep this order the same as the constructor's initializer list
	glm::vec3 m_position;
	glm::vec3 m_rotation;      // degrees
	glm::vec3 m_scale;
	float m_fit;
	Model m_model;

	std::shared_ptr<Texture> m_aluminium;
	std::shared_ptr<Texture> m_grille;
	std::shared_ptr<Texture> m_trim;

	// One entry per material in the model (m_model.parts()).
	// Empty = that material has no texture, so it is drawn in its .mtl colour.
	std::vector<std::shared_ptr<Texture>> m_partTextures;
};
