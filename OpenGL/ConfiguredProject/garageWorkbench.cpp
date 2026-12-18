#include "GarageWorkbench.h"

#include <fstream>
#include <iostream>
#include <stdexcept>
#include <algorithm>
#include <cctype>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

static bool workbenchFileCheck(const std::string& path)
{
    std::ifstream f(path, std::ios::binary);
    return f.good();
}

static const std::string& requireWorkbenchFile(const std::string& path)
{
    if (!workbenchFileCheck(path))
    {
        throw std::runtime_error("File not found: " + path);
    }
    return path;
}


// Convert material names to lowercase
static std::string lowerWorkbenchName(std::string name)
{
    std::transform(
        name.begin(),
        name.end(),
        name.begin(),
        [](unsigned char c)
        {
            return static_cast<char>(std::tolower(c));
        }
    );

    return name;
}


struct WorkbenchSurface
{
    float roughness;
    float metallic;
    float clearcoat;
};


static WorkbenchSurface workbenchSurfaceFor(
    const std::string& materialName)
{
    std::string name = lowerWorkbenchName(materialName);

    // Wooden worktop
    if (name.find("top") != std::string::npos ||
        name.find("wood") != std::string::npos)
    {
        return { 0.65f, 0.0f, 0.1f };
    }

    // Metal frame
    if (name.find("metal") != std::string::npos ||
        name.find("steel") != std::string::npos)
    {
        return { 0.28f, 0.85f, 0.0f };
    }

    // Painted surfaces
    if (name.find("paint") != std::string::npos)
    {
        return { 0.35f, 0.05f, 0.2f };
    }

    // Pegboard and other surfaces
    if (name.find("peg") != std::string::npos)
    {
        return { 0.75f, 0.0f, 0.0f };
    }

    return { 0.5f, 0.0f, 0.0f };
}


GarageWorkbench::GarageWorkbench(
    const std::string& modelPath,
    const std::string& mtlPath,
    const std::string& pegTexturePath,
    const std::string& topTexturePath,
    const std::string& topNormalPath,
    const glm::vec3& position
)
    : m_position(position),
    m_rotation(0.0f,-90.0f,0.0f),
    m_scale(0.8f),

    m_model(
        requireWorkbenchFile(modelPath),
        requireWorkbenchFile(mtlPath)
    ),

    m_pegTexture(
        requireWorkbenchFile(pegTexturePath),
        "diffuse"
    ),

    m_topTexture(
        requireWorkbenchFile(topTexturePath),
        "diffuse"
    ),

    m_topNormal(
        requireWorkbenchFile(topNormalPath),
        "normal"
    )
{
    const std::vector<Model::Part>& parts = m_model.parts();

    std::cout << "[GarageWorkbench] "
        << parts.size() << " materials:" << std::endl;

    for (const auto& part : parts)
    {
        std::cout << "  \"" << part.name << "\"";

        std::string name = lowerWorkbenchName(part.name);

        if (name.find("peg") != std::string::npos)
            std::cout << " -> Peg texture";

        else if (name.find("top") != std::string::npos)
            std::cout << " -> Top texture + normal map";

        else
            std::cout << " -> Default material";

        std::cout << std::endl;
    }

    std::cout << std::endl;
}


GarageWorkbench::~GarageWorkbench()
{
}


void GarageWorkbench::draw(Shader& shader, Camera& camera)
{
    shader.Activate();

    glUniformMatrix4fv(glGetUniformLocation(shader.id, "camMatrix"), 1, GL_FALSE, glm::value_ptr(camera.cameraMatrix));

    // Model transformation
    glm::mat4 model = glm::translate(glm::mat4(1.0f), m_position);
    model = glm::rotate(model, glm::radians(m_rotation.x), glm::vec3(1, 0, 0));
    model = glm::rotate(model, glm::radians(m_rotation.y), glm::vec3(0, 1, 0));
    model = glm::rotate(model, glm::radians(m_rotation.z), glm::vec3(0, 0, 1));
    model = glm::scale(model, m_scale);
    glUniformMatrix4fv(glGetUniformLocation(shader.id, "model"), 1, GL_FALSE, glm::value_ptr(model));

    // Camera position
    glUniform3f(glGetUniformLocation(shader.id, "camPos"), camera.Position.x, camera.Position.y, camera.Position.z);
    camera.Matrix(shader, "camMatrix");

    // Textured rendering
    glUniform1i(glGetUniformLocation(shader.id, "untextured"), 0);
    glUniform1i(glGetUniformLocation(shader.id, "useTexture"), GL_TRUE);

    // Texture samplers
    glUniform1i(glGetUniformLocation(shader.id, "diffuse0"), 0);
    glUniform1i(glGetUniformLocation(shader.id, "normalMap"), 2);

    // Environment lighting
    glUniform1f(glGetUniformLocation(shader.id, "environmentDiffuseStrength"), envDiffStrength);
    glUniform1f(glGetUniformLocation(shader.id, "environmentReflectionStrength"), envReflStrength);

    GLint colourLoc = glGetUniformLocation(shader.id, "materialColor");
    GLint roughnessLoc = glGetUniformLocation(shader.id, "roughness");
    GLint metallicLoc = glGetUniformLocation(shader.id, "metallic");
    GLint clearcoatLoc = glGetUniformLocation(shader.id, "clearcoat");
    GLint normalEnabledLoc = glGetUniformLocation(shader.id, "useNormalMap");

    const std::vector<Model::Part>& parts = m_model.parts();

    // Draw each material separately
    for (size_t i = 0; i < parts.size(); ++i)
    {
        std::string name = lowerWorkbenchName(parts[i].name);
        bool isPeg = name.find("peg") != std::string::npos;
        bool isTop = name.find("top") != std::string::npos;

        glUniform1i(glGetUniformLocation(shader.id, "untextured"), (isPeg || isTop) ? 0 : 1);

        // Select diffuse texture
        glActiveTexture(GL_TEXTURE0);
        if (isPeg) { m_pegTexture.bind(); }
        else if (isTop) { m_topTexture.bind(); }
        else { glBindTexture(GL_TEXTURE_2D, 0); } // Other materials use MTL diffuse colour

        // Select normal map
        glActiveTexture(GL_TEXTURE2);
        if (isTop) { m_topNormal.bind(); }
        else { glBindTexture(GL_TEXTURE_2D, 0); }

        glActiveTexture(GL_TEXTURE0);

        // Material colour
        glUniform3f(colourLoc, parts[i].diffuse.x, parts[i].diffuse.y, parts[i].diffuse.z);

        // Material properties
        WorkbenchSurface surface = workbenchSurfaceFor(parts[i].name);
        glUniform1f(roughnessLoc, surface.roughness);
        glUniform1f(metallicLoc, surface.metallic);
        glUniform1f(clearcoatLoc, surface.clearcoat);

        glUniform1f(glGetUniformLocation(shader.id, "specStrength"), 1.0f);
        glUniform1i(glGetUniformLocation(shader.id, "useSpecMap"), GL_FALSE);

        // Draw material part
        m_model.drawPart(i);
    }

    // Restore active texture unit
    glActiveTexture(GL_TEXTURE0);
    glUniform1i(glGetUniformLocation(shader.id, "untextured"), 0);
}