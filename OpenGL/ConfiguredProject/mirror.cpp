
#include "Mirror.h"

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

Mirror::Mirror(
    const std::string& modelPath,
    const std::string& mtlPath,
    const glm::vec3& position
)
    : m_position(position),
    m_rotation(25.0f, 320.0f,-10.0f),
    m_scale(0.8f),
    m_model(requireFile(modelPath), requireFile(mtlPath))
{
    const std::vector<Model::Part>& parts = m_model.parts();

    std::cout << "[Mirror] " << parts.size()
        << " materials:" << std::endl;

    for (const auto& part : parts)
    {
        std::cout << "  \"" << part.name
            << "\" -> Mirror material" << std::endl;
    }

    std::cout << std::endl;
}

Mirror::~Mirror()
{
}

struct Surface
{
    float roughness;
    float metallic;
    float clearcoat;
};

static Surface surfaceFor(const std::string& n)
{
    // Mirror glass: smooth reflective surface
    if (n.find("glass") != std::string::npos ||
        n.find("Glass") != std::string::npos ||
        n.find("mirror") != std::string::npos ||
        n.find("Mirror") != std::string::npos)
    {
        return { 0.02f, 1.0f, 0.0f };
    }

    // Chrome frame
    if (n.find("chrome") != std::string::npos ||
        n.find("Chrome") != std::string::npos ||
        n.find("metal") != std::string::npos ||
        n.find("Metal") != std::string::npos)
    {
        return { 0.12f, 1.0f, 0.0f };
    }

    // Plastic frame
    if (n.find("plastic") != std::string::npos ||
        n.find("Plastic") != std::string::npos)
    {
        return { 0.45f, 0.0f, 0.0f };
    }

    // Default
    return { 0.08f, 1.0f, 0.0f };
}

void Mirror::draw(Shader& shader, Camera& camera)
{
    shader.Activate();

    glm::mat4 model = glm::translate(glm::mat4(1.0f), m_position);

    model = glm::rotate(model, glm::radians(m_rotation.x), glm::vec3(1, 0, 0));
    model = glm::rotate(model, glm::radians(m_rotation.y), glm::vec3(0, 1, 0));
    model = glm::rotate(model, glm::radians(m_rotation.z), glm::vec3(0, 0, 1));
    model = glm::scale(model, m_scale);

    glUniformMatrix4fv(glGetUniformLocation(shader.id, "model"), 1, GL_FALSE, glm::value_ptr(model));
    glUniform3f(glGetUniformLocation(shader.id, "camPos"), camera.Position.x, camera.Position.y, camera.Position.z);
    camera.Matrix(shader, "camMatrix");

    // No external textures
    glUniform1i(glGetUniformLocation(shader.id, "untextured"), 1);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, 0);

    GLint colourLoc = glGetUniformLocation(shader.id, "materialColor");

    const std::vector<Model::Part>& parts = m_model.parts();

    for (size_t i = 0; i < parts.size(); ++i)
    {
        glUniform3f(colourLoc, parts[i].diffuse.x, parts[i].diffuse.y, parts[i].diffuse.z);
        Surface s = surfaceFor(parts[i].name);
        glUniform1f(glGetUniformLocation(shader.id, "roughness"), s.roughness);
        glUniform1f(glGetUniformLocation(shader.id, "metallic"), s.metallic);
        glUniform1f(glGetUniformLocation(shader.id, "clearcoat"), s.clearcoat);
        glUniform1f(glGetUniformLocation(shader.id, "specStrength"), 1.0f);
        glUniform1i(glGetUniformLocation(shader.id, "useSpecMap"), GL_FALSE);
        glUniform1f(glGetUniformLocation(shader.id, "environmentDiffuseStrength"), envDiffStrength);
        glUniform1f(glGetUniformLocation(shader.id, "environmentReflectionStrength"), envReflStrength);
        m_model.drawPart(i);
    }

    glActiveTexture(GL_TEXTURE0);

    glUniform1i(
        glGetUniformLocation(shader.id, "untextured"),
        0
    );
}
