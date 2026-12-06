#include "table.h"

// Checks if the file is good
static bool fileCheck(const std::string& path)
{
	std::ifstream f(path, std::ios::binary);
	return f.good();
}

static const std::string& requireFile(const std::string& path)
{
	if (!fileCheck(path))
	{
		throw std::runtime_error("File not found: " + path);
	}
	return path;
}

Table::Table(const std::string& modelPath, const std::string& textureSpec, const std::string& textureDiff)
	: m_position(0.5f, 0.1f, 0.5f),
	m_rotation(0.0f),
	m_scale(2.0f),
	m_fit(0.001f),
	m_model(modelPath),
	m_diffuse(textureSpec, "specular")
{
	requireFile(modelPath);
	requireFile(textureSpec);
	requireFile(textureDiff);

	if (!textureSpec.empty())
	{
		m_specular = std::make_shared<Texture>(textureSpec, "specular");
	}

	// Debug Code
	//std::cout << "Table: " << m_position.x << ", " << m_position.y << ", " << m_position.z << std::endl;
	//std::cout << "Table size: " << m_scale.x << ", " << m_scale.y << ", " << m_scale.z << std::endl;
	//std::cout << "Table successfully constructed!" << std::endl;

};

Table::~Table()
{}



void Table::draw(Shader& shader, Camera& camera)
{
	shader.Activate();

	glm::mat4 model = glm::translate(glm::mat4(1.0f), m_position);
	model = glm::rotate(model, glm::radians(m_rotation.x), glm::vec3(1, 0, 0));
	model = glm::rotate(model, glm::radians(m_rotation.y), glm::vec3(0, 1, 0));
	model = glm::rotate(model, glm::radians(m_rotation.z), glm::vec3(0, 0, 1));
	model = glm::scale(model, m_scale * m_fit);
	glUniformMatrix4fv(glGetUniformLocation(shader.id, "model"), 1, GL_FALSE, glm::value_ptr(model));

	glUniform3f(glGetUniformLocation(shader.id, "camPos"),
				camera.Position.x, camera.Position.y, camera.Position.z);
				camera.Matrix(shader, "camMatrix");

	glActiveTexture(GL_TEXTURE0);
	m_diffuse.bind();
	glUniform1i(glGetUniformLocation(shader.id, "diffuse0"), 0);

	glActiveTexture(GL_TEXTURE0 + 1);
	if 
		(m_specular) m_specular->bind();

	else  
		glBindTexture(GL_TEXTURE_2D, 0);    

	glUniform1i(glGetUniformLocation(shader.id, "specular0"), 1);

	m_model.draw(shader);

	glActiveTexture(GL_TEXTURE0);
}