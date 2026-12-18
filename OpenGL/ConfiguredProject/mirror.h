#pragma once

#include <string>

#include <glm/glm.hpp>

#include "shader.h"
#include "model.h"
#include "camera.h"

class Mirror
{
public:
    Mirror(
        const std::string& modelPath,
        const std::string& mtlPath,
        const glm::vec3& position
    );

    ~Mirror();

    void setPosition(const glm::vec3& p) { m_position = p; }
    void setRotation(const glm::vec3& degrees) { m_rotation = degrees; }
    void setScale(const glm::vec3& s) { m_scale = s; }

    void draw(Shader& shader, Camera& camera);

private:
    glm::vec3 m_position;
    glm::vec3 m_rotation;
    glm::vec3 m_scale;

    Model m_model;

    float envDiffStrength = 0.0f;
    float envReflStrength = 1.0f;
};
