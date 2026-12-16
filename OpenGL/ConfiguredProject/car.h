#pragma once

#include <memory>
#include <string>
#include <vector>
#include <map>

#include "shader.h"
#include "model.h"
#include "texture.h"
#include "camera.h"

struct CarMaterialTextures
{
    std::string diffusePath;
    std::string normalPath; 
};

class Car
{
public:
    Car(
        const std::string& modelPath,
        const std::string& mtlPath,
        const std::map<std::string, CarMaterialTextures>& materials,
        const glm::vec3& position
    );

    ~Car();

    void setPosition(const glm::vec3& p) { m_position = p; }
    void setRotation(const glm::vec3& degrees) { m_rotation = degrees; }
    void setScale(const glm::vec3& s) { m_scale = s; }

    void draw(Shader& shader, Camera& camera);

private:
    struct MaterialTextures
    {
        std::shared_ptr<Texture> diffuse;
        std::shared_ptr<Texture> normal;
    };

    glm::vec3 m_position;
    glm::vec3 m_rotation;
    glm::vec3 m_scale;

    float m_fit;

    Model m_model;

    std::map<std::string, MaterialTextures> m_materialTextures;
};
