#pragma once

#include <memory>
#include <string>
#include <vector>

#include <glm/glm.hpp>

#include "shader.h"
#include "camera.h"
#include "Mesh.h"

class Garage
{
public:
	static constexpr float HALF_WIDTH = 2.25f;    
	static constexpr float HALF_DEPTH = 3.0f;
	static constexpr float HEIGHT = 3.5f;
	static constexpr float DOOR_HALF_WIDTH = 1.5f;
	static constexpr float DOOR_HEIGHT = 2.8f;

	struct Maps
	{
		std::string diffuse;
		std::string specular;
	};

	Garage(const Maps& wall, const Maps& ceiling, const Maps& door);

	void draw(Shader& shader, Camera& camera);

private:
	struct Surface
	{
		std::shared_ptr<Mesh> mesh;
		float roughness;
		float metallic;
	};

	void addQuad(const Maps& maps, const glm::vec3& a, const glm::vec3& b,
		const glm::vec3& c, const glm::vec3& d, const glm::vec3& normal,
		float roughness, float metallic);

	std::vector<Surface> m_surfaces;
};
