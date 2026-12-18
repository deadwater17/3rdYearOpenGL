#include "car.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <stdexcept>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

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

// Just ignores the upper and lower cases
static bool containsWord(const std::string& text, const std::string& word)
{
	std::string lower = text;
	std::transform(lower.begin(), lower.end(), lower.begin(),
		[](unsigned char c) { return (char)std::tolower(c); });
	return lower.find(word) != std::string::npos;
}

Car::Car(const std::string& modelPath, const std::string& mtlPath,
	const std::string& aluminiumPath, const std::string& grillePath, const std::string& trimPath
	, const glm::vec3& position)
	: m_position(position),
	m_rotation(0.0f),
	m_scale(0.8f),
	m_fit(0.001f),
	m_model(requireFile(modelPath), requireFile(mtlPath))
{
	m_aluminium = std::make_shared<Texture>(requireFile(aluminiumPath), "diffuse");
	m_grille = std::make_shared<Texture>(requireFile(grillePath), "diffuse");
	m_trim = std::make_shared<Texture>(requireFile(trimPath), "diffuse");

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

	std::cout << "" << std::endl;
}

Car::~Car()
{}

struct Surface { 
	float roughness, metallic, clearcoat; 
	float subsurface, sheen, sheenTint, specularTint;
};

static Surface surfaceFor(const std::string& n)
{
	//									rough  metal  coat   sss   sheen  sTint  specTint
	if (containsWord(n, "alumin")) return { 0.30f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
	if (containsWord(n, "grille")) return { 0.50f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
	if (containsWord(n, "trim"))   return { 0.60f, 0.0f, 0.0f, 0.0f, 0.3f, 0.5f, 0.0f };
	if (containsWord(n, "tire") || containsWord(n, "tyre") || containsWord(n, "rubber"))
		return { 0.90f, 0.0f, 0.0f, 0.0f, 0.5f, 0.5f, 0.0f };   // rubber gets sheen
	if (containsWord(n, "glass"))  return { 0.05f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
	return { 0.35f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.3f };       // paint: tinted highlight
}

void Car::draw(Shader& shader, Camera& camera)
{
	shader.Activate();

	glUniformMatrix4fv(glGetUniformLocation(shader.id, "camMatrix"), 1, GL_FALSE, glm::value_ptr(camera.cameraMatrix));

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

		glActiveTexture(GL_TEXTURE0 + 1);
		if 
			(tex) tex->bind();
		else     
			glBindTexture(GL_TEXTURE_2D, 0);

		const Surface s = surfaceFor(parts[i].name);
		glUniform1f(glGetUniformLocation(shader.id, "roughness"), s.roughness);
		glUniform1f(glGetUniformLocation(shader.id, "metallic"), s.metallic);
		glUniform1f(glGetUniformLocation(shader.id, "clearcoat"), s.clearcoat);
		glUniform1f(glGetUniformLocation(shader.id, "subsurface"), 0.0f);
		glUniform1f(glGetUniformLocation(shader.id, "sheen"), 0.0f);
		glUniform1f(glGetUniformLocation(shader.id, "sheenTint"), 0.0f);
		glUniform1f(glGetUniformLocation(shader.id, "specularTint"), 0.0f);


		m_model.drawPart(i);
	}

	// The floor and table share this shader and expect textures
	glUniform1i(untexturedLoc, 0);
	glActiveTexture(GL_TEXTURE0);
}