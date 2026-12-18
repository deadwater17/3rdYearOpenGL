#pragma once

#include <string>

#include <glm/glm.hpp>

#include "shader.h"
#include "model.h"
#include "camera.h"
#include "texture.h"

class GarageWorkbench
{
public:
    GarageWorkbench(
        const std::string& modelPath,
        const std::string& mtlPath,
        const std::string& pegTexturePath,
        const std::string& topTexturePath,
        const std::string& topNormalPath,
        const glm::vec3& position
    );

    ~GarageWorkbench();

    void setPosition(const glm::vec3& p) { m_position = p; }
    void setRotation(const glm::vec3& degrees) { m_rotation = degrees; }
    void setScale(const glm::vec3& s) { m_scale = s; }

    void draw(Shader& shader, Camera& camera);

private:
    glm::vec3 m_position;
    glm::vec3 m_rotation;
    glm::vec3 m_scale;

    Model m_model;

    Texture m_pegTexture;
    Texture m_topTexture;
    Texture m_topNormal;

    float envDiffStrength = 1.0f;
    float envReflStrength = 0.8f;
};