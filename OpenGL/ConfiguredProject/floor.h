#pragma once

#include <memory>
#include <string>

#include <glm/glm.hpp>

#include "shader.h"
#include "camera.h"
#include "Mesh.h"
#include "texture.h"

class Floor
{
public:
	Floor(const std::string& armPath,
		const std::string& diffPath,
		const std::string& norPath,
		const glm::vec3& position, float width, float depth);

	void setPosition(const glm::vec3& p) { m_position = p; }

	void draw(Shader& shader, Camera& camera);

private:
	glm::vec3 m_position;
	std::shared_ptr<Mesh> m_mesh;

	float envDiffStrength = 1.0f;
	float envReflStrength = 0.0f;
};