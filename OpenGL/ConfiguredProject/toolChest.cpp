#include "ToolChest.h"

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

// Case-insensitive material name matching
static bool containsWord(
    const std::string& text,
    const std::string& word)
{
    std::string lower = text;

    std::transform(
        lower.begin(),
        lower.end(),
        lower.begin(),
        [](unsigned char c) {
            return (char)std::tolower(c);
        }
    );

    return lower.find(word) != std::string::npos;
}

ToolChest::ToolChest(
    const std::string& modelPath,
    const std::string& mtlPath,
    const glm::vec3& position
)
    : m_position(position),
    m_rotation(0.0f),
    m_scale(0.8f),
    m_model(requireFile(modelPath), requireFile(mtlPath))
{
    const std::vector<Model::Part>& parts = m_model.parts();

    std::cout << "[ToolChest] " << parts.size()
        << " materials:" << std::endl;

    for (const auto& part : parts)
    {
        std::cout << "  \"" << part.name
            << "\" -> MTL material colour" << std::endl;
    }

    std::cout << std::endl;
}

ToolChest::~ToolChest()
{
}

struct Surface
{
    float roughness;
    float metallic;
    float clearcoat;
};

// Assign material properties according to material names
static Surface surfaceFor(const std::string& n)
{
    // Metallic surfaces
    if (containsWord(n, "metal") ||
        containsWord(n, "steel") ||
        containsWord(n, "iron"))
    {
        return { 0.35f, 1.0f, 0.0f };
    }

    // Chrome handles and polished metal
    if (containsWord(n, "chrome") ||
        containsWord(n, "handle"))
    {
        return { 0.15f, 1.0f, 0.0f };
    }

    // Painted tool chest body
    if (containsWord(n, "paint") ||
        containsWord(n, "body") ||
        containsWord(n, "cabinet"))
    {
        return { 0.30f, 0.0f, 0.8f };
    }

    // Plastic components
    if (containsWord(n, "plastic"))
    {
        return { 0.55f, 0.0f, 0.0f };
    }

    // Rubber feet and grips
    if (containsWord(n, "rubber"))
    {
        return { 0.90f, 0.0f, 0.0f };
    }

    // Glass or transparent components
    if (containsWord(n, "glass"))
    {
        return { 0.08f, 0.0f, 0.0f };
    }

    // Default material
    return { 0.40f, 0.0f, 0.2f };
}

void ToolChest::draw(Shader& shader, Camera& camera)
{
    shader.Activate();

    // Model transformation
    glm::mat4 model = glm::translate(glm::mat4(1.0f), m_position);
    model = glm::rotate(model, glm::radians(m_rotation.x), glm::vec3(1, 0, 0));
    model = glm::rotate(model, glm::radians(m_rotation.y), glm::vec3(0, 1, 0));
    model = glm::rotate(model, glm::radians(m_rotation.z), glm::vec3(0, 0, 1));
    model = glm::scale(model, m_scale);
    glUniformMatrix4fv(glGetUniformLocation(shader.id, "model"), 1, GL_FALSE, glm::value_ptr(model));

    // Camera
    glUniform3f(glGetUniformLocation(shader.id, "camPos"), camera.Position.x, camera.Position.y, camera.Position.z);
    camera.Matrix(shader, "camMatrix");

    // No texture maps are used
    glUniform1i(glGetUniformLocation(shader.id, "untextured"), 1);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, 0);

    GLint colourLoc = glGetUniformLocation(shader.id, "materialColor");

    // Draw each material separately
    const std::vector<Model::Part>& parts = m_model.parts();

    for (size_t i = 0; i < parts.size(); ++i)
    {
        // Use the diffuse colour defined in the MTL file
        glUniform3f(colourLoc, parts[i].diffuse.x, parts[i].diffuse.y, parts[i].diffuse.z);

        // Assign PBR material properties
        const Surface s = surfaceFor(parts[i].name);
        glUniform1f(glGetUniformLocation(shader.id, "roughness"), s.roughness);
        glUniform1f(glGetUniformLocation(shader.id, "metallic"), s.metallic);
        glUniform1f(glGetUniformLocation(shader.id, "clearcoat"), s.clearcoat);
        glUniform1f(glGetUniformLocation(shader.id, "environmentDiffuseStrength"), envDiffStrength);
        glUniform1f(glGetUniformLocation(shader.id, "environmentReflectionStrength"), envReflStrength);

        m_model.drawPart(i);
    }

    // Restore texture state for other objects
    glActiveTexture(GL_TEXTURE0);
    glUniform1i(glGetUniformLocation(shader.id, "untextured"), 0);
}
