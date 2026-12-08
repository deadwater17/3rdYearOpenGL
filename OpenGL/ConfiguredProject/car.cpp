#include "car.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <stdexcept>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

// Checks if the file is good
static bool fileCheck(const std::string& path)
{
	std::ifstream f(path, std::ios::binary);
	return f.good();
}

// Returns the path unchanged, or throws a clear "File not found" message
static const std::string& requireFile(const std::string& path)
{
	if (!fileCheck(path))
	{
		throw std::runtime_error("File not found: " + path);
	}
	return path;
}

// True if 'text' contains 'word', ignoring upper/lower case
static bool containsWord(const std::string& text, const std::string& word)
{
	std::string lower = text;
	std::transform(lower.begin(), lower.end(), lower.begin(),
		[](unsigned char c) { return (char)std::tolower(c); });
	return lower.find(word) != std::string::npos;
}

Car::Car(const std::string& modelPath, const std::string& mtlPath,
	const std::string& aluminiumPath, const std::string& grillePath, const std::string& trimPath)
	: m_position(-0.5f, 0.0f, -0.5f),
	m_rotation(0.0f),
	m_scale(0.5f),
	m_fit(0.001f),
	m_model(requireFile(modelPath), requireFile(mtlPath))
{
	// requireFile() is called right before each load so a wrong path names the file
	m_aluminium = std::make_shared<Texture>(requireFile(aluminiumPath), "diffuse");
	m_grille = std::make_shared<Texture>(requireFile(grillePath), "diffuse");
	m_trim = std::make_shared<Texture>(requireFile(trimPath), "diffuse");

	// Choose a texture for each material from its name in the .mtl.
	// "alumin" matches both "aluminium" and "aluminum".
	const std::vector<Model::Part>& parts = m_model.parts();

	std::cout << "[Car] " << parts.size() << " materials:" << std::endl;
	for (size_t i = 0; i < parts.size(); ++i)
	{
		std::shared_ptr<Texture> tex;
		const char* label = "no texture (drawn in its .mtl colour)";

		if (containsWord(parts[i].name, "alumin")) { tex = m_aluminium; label = "aluminium texture"; }
		else if (containsWord(parts[i].name, "grille")) { tex = m_grille; label = "grille texture"; }
		else if (containsWord(parts[i].name, "trim")) { tex = m_trim; label = "trim texture"; }

		m_partTextures.push_back(tex);
		std::cout << "  \"" << parts[i].name << "\" -> " << label << std::endl;
	}
}

Car::~Car()
{
}

void Car::draw(Shader& shader, Camera& camera)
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

	glUniform1i(glGetUniformLocation(shader.id, "diffuse0"), 0);
	glUniform1i(glGetUniformLocation(shader.id, "specular0"), 1);

	const GLint untexturedLoc = glGetUniformLocation(shader.id, "untextured");
	const GLint colourLoc = glGetUniformLocation(shader.id, "materialColor");

	// Draw the car one material at a time
	const std::vector<Model::Part>& parts = m_model.parts();
	for (size_t i = 0; i < parts.size(); ++i)
	{
		const std::shared_ptr<Texture>& tex = m_partTextures[i];

		glActiveTexture(GL_TEXTURE0);
		if (tex)
		{
			tex->bind();
			glUniform1i(untexturedLoc, 0);
		}
		else
		{
			// No texture: the shader uses the material's colour from the .mtl instead
			glBindTexture(GL_TEXTURE_2D, 0);
			glUniform1i(untexturedLoc, 1);
			glUniform3f(colourLoc, parts[i].diffuse.x, parts[i].diffuse.y, parts[i].diffuse.z);
		}

		// The same texture doubles as the specular map (unit 1): bright metal gets highlights,
		// dark parts stay matte. Untextured materials get none.
		glActiveTexture(GL_TEXTURE0 + 1);
		if (tex) tex->bind();
		else     glBindTexture(GL_TEXTURE_2D, 0);

		m_model.drawPart(i);
	}

	// The floor and table share this shader and expect textures
	glUniform1i(untexturedLoc, 0);
	glActiveTexture(GL_TEXTURE0);
}