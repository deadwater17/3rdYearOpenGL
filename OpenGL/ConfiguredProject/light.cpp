#include "light.h"

#include <vector>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

Light::Light(const glm::vec3& position, const glm::vec4& color)
	: m_position(position),
	m_color(color),
	m_shader("light.vert", "light.frag")
{
	const float s = 0.1f;

	std::vector<Vertex> vertices =
	{
		Vertex{glm::vec3(-s, -s,  s)},
		Vertex{glm::vec3(-s, -s, -s)},
		Vertex{glm::vec3(s, -s, -s)},
		Vertex{glm::vec3(s, -s,  s)},
		Vertex{glm::vec3(-s,  s,  s)},
		Vertex{glm::vec3(-s,  s, -s)},
		Vertex{glm::vec3(s,  s, -s)},
		Vertex{glm::vec3(s,  s,  s)}
	};

	// Two triangles per face, six faces
	std::vector<GLuint> indices =
	{
		0, 1, 2,
		0, 2, 3,
		0, 4, 7,
		0, 7, 3,
		3, 7, 6,
		3, 6, 2,
		2, 6, 5,
		2, 5, 1,
		1, 5, 4,
		1, 4, 0,
		4, 5, 6,
		4, 6, 7
	};

	std::vector<Texture> noTextures;    // the cube is a flat colour

	m_mesh = std::make_shared<Mesh>(vertices, indices, noTextures);
}

void Light::applyTo(Shader& shader) const
{
	shader.Activate();
	glUniform4f(glGetUniformLocation(shader.id, "lightColor"),
		m_color.x, m_color.y, m_color.z, m_color.w);
	glUniform3f(glGetUniformLocation(shader.id, "lightPos"),
		m_position.x, m_position.y, m_position.z);
}

void Light::draw(Camera& camera)
{
	m_shader.Activate();

	glm::mat4 model = glm::translate(glm::mat4(1.0f), m_position);

	glUniformMatrix4fv(
		glGetUniformLocation(m_shader.id, "model"),
		1, GL_FALSE, glm::value_ptr(model)
	);

	glUniform4f(
		glGetUniformLocation(m_shader.id, "lightColor"),
		m_color.x, m_color.y, m_color.z, m_color.w
	);

	m_mesh->draw(m_shader, camera);
}