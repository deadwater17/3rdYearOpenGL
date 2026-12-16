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

static std::string lowerCase(std::string text)
{
    std::transform(
        text.begin(),
        text.end(),
        text.begin(),
        [](unsigned char c)
        {
            return static_cast<char>(std::tolower(c));
        }
    );

    return text;
}

static std::string requireFile(const std::string& path)
{
    std::cout << "Checking file: " << path << std::endl;

    if (path.empty() || !fileCheck(path))
    {
        std::cerr << "FILE NOT FOUND: " << path << std::endl;
        throw std::runtime_error("File not found: " + path);
    }

    return path;
}

Car::Car(
    const std::string& modelPath,
    const std::string& mtlPath,
    const std::map<std::string, CarMaterialTextures>& materials,
    const glm::vec3& position
)
    : m_position(position),
    m_rotation(0.0f),
    m_scale(0.6f),
    m_fit(1.0f),
    m_model(requireFile(modelPath), requireFile(mtlPath))
{
    // Load all supplied material textures
    for (const auto& entry : materials)
    {
        MaterialTextures textures;

        if (!entry.second.diffusePath.empty())
        {
            textures.diffuse = std::make_shared<Texture>(
                requireFile(entry.second.diffusePath),
                "diffuse"
            );
        }

        if (!entry.second.normalPath.empty())
        {
            textures.normal = std::make_shared<Texture>(
                requireFile(entry.second.normalPath),
                "normal"
            );
        }

        m_materialTextures[lowerCase(entry.first)] = textures;
    }

    // Report which textures are assigned to each OBJ material
    const std::vector<Model::Part>& parts = m_model.parts();

    std::cout << "\n[Car] Loaded " << parts.size()
        << " material parts:\n";

    for (const auto& part : parts)
    {
        std::string name = lowerCase(part.name);

        auto found = m_materialTextures.find(name);

        if (found != m_materialTextures.end())
        {
            std::cout << "  " << part.name << " -> ";

            if (found->second.diffuse)
                std::cout << "Diffuse ";

            if (found->second.normal)
                std::cout << "+ Normal";

            std::cout << std::endl;
        }
        else
        {
            std::cout << "  " << part.name
                << " -> MTL colour" << std::endl;
        }
    }

    std::cout << std::endl;
}

Car::~Car()
{
}

void Car::draw(Shader& shader, Camera& camera)
{
    shader.Activate();

    glm::mat4 model = glm::translate(
        glm::mat4(1.0f), m_position
    );

    model = glm::rotate(
        model, glm::radians(m_rotation.x),
        glm::vec3(1, 0, 0)
    );

    model = glm::rotate(
        model, glm::radians(m_rotation.y),
        glm::vec3(0, 1, 0)
    );

    model = glm::rotate(
        model, glm::radians(m_rotation.z),
        glm::vec3(0, 0, 1)
    );

    model = glm::scale(model, m_scale * m_fit);

    glUniformMatrix4fv(
        glGetUniformLocation(shader.id, "model"),
        1, GL_FALSE, glm::value_ptr(model)
    );

    glUniform3f(
        glGetUniformLocation(shader.id, "camPos"),
        camera.Position.x,
        camera.Position.y,
        camera.Position.z
    );

    camera.Matrix(shader, "camMatrix");

    glUniform1i(
        glGetUniformLocation(shader.id, "diffuse0"), 0
    );

    glUniform1i(
        glGetUniformLocation(shader.id, "normal0"), 2
    );

    GLint untexturedLoc =
        glGetUniformLocation(shader.id, "untextured");

    GLint colourLoc =
        glGetUniformLocation(shader.id, "materialColor");

    GLint useNormalLoc =
        glGetUniformLocation(shader.id, "useNormalMap");

    const std::vector<Model::Part>& parts = m_model.parts();

    for (size_t i = 0; i < parts.size(); ++i)
    {
        std::string name = lowerCase(parts[i].name);

        auto found = m_materialTextures.find(name);

        std::shared_ptr<Texture> diffuse;
        std::shared_ptr<Texture> normal;

        if (found != m_materialTextures.end())
        {
            diffuse = found->second.diffuse;
            normal = found->second.normal;
        }

        // Diffuse texture
        glActiveTexture(GL_TEXTURE0);

        if (diffuse)
        {
            diffuse->bind();
            glUniform1i(untexturedLoc, 0);
        }
        else
        {
            glBindTexture(GL_TEXTURE_2D, 0);

            glUniform1i(untexturedLoc, 1);

            glUniform3f(
                colourLoc,
                parts[i].diffuse.x,
                parts[i].diffuse.y,
                parts[i].diffuse.z
            );
        }

        // Normal texture
        glActiveTexture(GL_TEXTURE2);

        if (normal)
        {
            normal->bind();

            if (useNormalLoc >= 0)
                glUniform1i(useNormalLoc, 1);
        }
        else
        {
            glBindTexture(GL_TEXTURE_2D, 0);

            if (useNormalLoc >= 0)
                glUniform1i(useNormalLoc, 0);
        }

        // Draw this material section
        m_model.drawPart(i);
    }

    // Restore active texture unit
    glActiveTexture(GL_TEXTURE0);
}
