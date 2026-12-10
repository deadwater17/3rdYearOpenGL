#include "floor.h"

#include <vector>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

static const float TEXTURE_TILE = 2.0f;

Floor::Floor(const std::string& diffusePath, const std::string& specularPath,
	const glm::vec3& position, float width, float depth)
	: m_position(position)
{
	float halfW = width * 0.5f;
	float halfD = depth * 0.5f;

	float repeatU = width / TEXTURE_TILE;
	float repeatV = depth / TEXTURE_TILE;

	std::vector<Vertex> vertices =
	{
		Vertex{glm::vec3(-halfW, 0.0f,  halfD), glm::vec3(0.0f, 1.0f, 0.0f), glm::vec3(1.0f, 1.0f, 1.0f), glm::vec2(0.0f,    0.0f)},
		Vertex{glm::vec3(-halfW, 0.0f, -halfD), glm::vec3(0.0f, 1.0f, 0.0f), glm::vec3(1.0f, 1.0f, 1.0f), glm::vec2(0.0f,    repeatV)},
		Vertex{glm::vec3(halfW, 0.0f, -halfD), glm::vec3(0.0f, 1.0f, 0.0f), glm::vec3(1.0f, 1.0f, 1.0f), glm::vec2(repeatU, repeatV)},
		Vertex{glm::vec3(halfW, 0.0f,  halfD), glm::vec3(0.0f, 1.0f, 0.0f), glm::vec3(1.0f, 1.0f, 1.0f), glm::vec2(repeatU, 0.0f)}
	};

	// Two triangles make the rectangle
	std::vector<GLuint> indices = { 0, 1, 2,
									0, 2, 3 };

	std::vector<Texture> textures;
	textures.reserve(2);
	textures.push_back(Texture(diffusePath, "diffuse"));
	textures.push_back(Texture(specularPath, "specular"));

	m_mesh = std::make_shared<Mesh>(vertices, indices, textures);
}

void Floor::draw(Shader& shader, Camera& camera)
{
	shader.Activate();

	// The floor sets its own model matrix, so it no longer depends on what the
	// table or car left in the shared "model" uniform
	glm::mat4 model = glm::translate(glm::mat4(1.0f), m_position);
	glUniformMatrix4fv(glGetUniformLocation(shader.id, "model"), 1, GL_FALSE, glm::value_ptr(model));

	m_mesh->draw(shader, camera);
}