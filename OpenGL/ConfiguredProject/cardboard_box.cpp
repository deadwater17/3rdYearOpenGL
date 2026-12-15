#include "cardboard_box.h"

#include <fstream>
#include <stdexcept>

static const std::string& requireFile(const std::string& path)
{
	if (!std::ifstream(path, std::ios::binary).good())
	{
		throw std::runtime_error("File not found: " + path);
	}
	return path;
}

CardboardBox::CardboardBox(const std::string& modelPath, const std::string& diffusePath, const std::string& specularPath)
	: m_position(0.0f, 0.1f, 0.0f),
	m_rotation(0.0f),
	m_scale(0.025f),
	m_model(requireFile(modelPath)),
	m_diffuse(requireFile(diffusePath), "diffuse"),
	m_specular(requireFile(specularPath), "specular")
{}

CardboardBox::~CardboardBox()
{}

void CardboardBox::draw(Shader& shader, Camera& camera)
{
	shader.Activate();

	glm::mat4 model = glm::translate(glm::mat4(1.0f), m_position);
	model = glm::rotate(model, glm::radians(m_rotation.x), glm::vec3(1, 0, 0));
	model = glm::rotate(model, glm::radians(m_rotation.y), glm::vec3(0, 1, 0));
	model = glm::rotate(model, glm::radians(m_rotation.z), glm::vec3(0, 0, 1));
	model = glm::scale(model, m_scale);
	glUniformMatrix4fv(glGetUniformLocation(shader.id, "model"), 1, GL_FALSE, glm::value_ptr(model));

	glUniform3f(glGetUniformLocation(shader.id, "camPos"),
		camera.Position.x, camera.Position.y, camera.Position.z);
	camera.Matrix(shader, "camMatrix");

	glActiveTexture(GL_TEXTURE0);
	m_diffuse.bind();
	glUniform1i(glGetUniformLocation(shader.id, "diffuse0"), 0);

	glActiveTexture(GL_TEXTURE1);
	m_specular.bind();
	glUniform1i(glGetUniformLocation(shader.id, "specular0"), 1);
	glUniform1i(glGetUniformLocation(shader.id, "useSpecMap"), 1);

	m_model.draw(shader);

	// Other objects keep their previous specular behaviour
	glUniform1i(glGetUniformLocation(shader.id, "useSpecMap"), 0);
	glActiveTexture(GL_TEXTURE0);
}