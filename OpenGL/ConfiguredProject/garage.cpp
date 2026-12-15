#include "garage.h"

#include <fstream>
#include <iostream>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

static const float TILE_SIZE = 2.0f;  

static std::string textureOrFallback(const std::string& path, const std::string& fallback)
{
	if (std::ifstream(path, std::ios::binary).good())
		return path;

	std::cout << "[Garage] " << path << " not found, using " << fallback << std::endl;
	return fallback;
}

Garage::Garage(const Maps& wallMaps, const Maps& ceilingMaps, const Maps& doorMaps)
{
	const float w = HALF_WIDTH, d = HALF_DEPTH, h = HEIGHT;
	const float dw = DOOR_HALF_WIDTH, dh = DOOR_HEIGHT;

	auto load = [](const Maps& m) -> Maps
		{
			return { textureOrFallback(m.diffuse, "resource/png/concrete_diffuse.png"),
					 textureOrFallback(m.specular, "resource/png/concrete.png") };
		};

	const Maps wall = load(wallMaps);
	const Maps ceiling = load(ceilingMaps);
	const Maps door = load(doorMaps);

	// Back wall
	addQuad(wall, { -w, 0, -d }, { w, 0, -d }, { w, h, -d }, { -w, h, -d }, { 0, 0, 1 }, 0.85f, 0.0f);
	// Left and right walls
	addQuad(wall, { -w, 0, d }, { -w, 0, -d }, { -w, h, -d }, { -w, h, d }, { 1, 0, 0 }, 0.85f, 0.0f);
	addQuad(wall, { w, 0, -d }, { w, 0, d }, { w, h, d }, { w, h, -d }, { -1, 0, 0 }, 0.85f, 0.0f);

	// Front wall
	addQuad(wall, { w, 0, d }, { dw, 0, d }, { dw, h, d }, { w, h, d }, { 0, 0, -1 }, 0.85f, 0.0f);
	addQuad(wall, { -dw, 0, d }, { -w, 0, d }, { -w, h, d }, { -dw, h, d }, { 0, 0, -1 }, 0.85f, 0.0f);
	addQuad(wall, { dw, dh, d }, { -dw, dh, d }, { -dw, h, d }, { dw, h, d }, { 0, 0, -1 }, 0.85f, 0.0f);

	// Ceiling
	addQuad(ceiling, { -w, h, -d }, { w, h, -d }, { w, h, d }, { -w, h, d }, { 0, -1, 0 }, 0.9f, 0.0f);

	// Open door
	const float y = dh + 0.05f;
	addQuad(door, { -dw, y, d - dh }, { dw, y, d - dh }, { dw, y, d }, { -dw, y, d }, { 0, -1, 0 }, 0.4f, 1.0f);
}

void Garage::addQuad(const Maps& maps, const glm::vec3& a, const glm::vec3& b,
	const glm::vec3& c, const glm::vec3& d, const glm::vec3& normal,
	float roughness, float metallic)
{
	const float u = glm::length(b - a) / TILE_SIZE;
	const float v = glm::length(d - a) / TILE_SIZE;
	const glm::vec3 white(1.0f);

	std::vector<Vertex> vertices =
	{
		Vertex{ a, normal, white, glm::vec2(0.0f, 0.0f) },
		Vertex{ b, normal, white, glm::vec2(u, 0.0f) },
		Vertex{ c, normal, white, glm::vec2(u, v) },
		Vertex{ d, normal, white, glm::vec2(0.0f, v) }
	};
	std::vector<GLuint> indices = { 0, 1, 2, 0, 2, 3 };

	// Mesh uploads the texture on first draw
	std::vector<Texture> textures;
	textures.reserve(2);
	textures.emplace_back(maps.diffuse, "diffuse");     // texture unit 0
	textures.emplace_back(maps.specular, "specular");   // texture unit 1

	m_surfaces.push_back({ std::make_shared<Mesh>(vertices, indices, textures), roughness, metallic });
}

void Garage::draw(Shader& shader, Camera& camera)
{
	shader.Activate();

	// Vertices are already in world space
	const glm::mat4 model(1.0f);
	glUniformMatrix4fv(glGetUniformLocation(shader.id, "model"), 1, GL_FALSE, glm::value_ptr(model));
	glUniform1i(glGetUniformLocation(shader.id, "useTexture"), 1);

	glUniform1i(glGetUniformLocation(shader.id, "useSpecMap"), 1);

	for (const Surface& s : m_surfaces)
	{
		glUniform1f(glGetUniformLocation(shader.id, "roughness"), s.roughness);
		glUniform1f(glGetUniformLocation(shader.id, "metallic"), s.metallic);
		s.mesh->draw(shader, camera);
	}

	// Other objects keep their previous specular behaviour
	glUniform1i(glGetUniformLocation(shader.id, "useSpecMap"), 0);
}
