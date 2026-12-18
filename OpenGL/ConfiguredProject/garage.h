
#pragma once

#include <memory>
#include <string>
#include <vector>

#include <glm/glm.hpp>

#include "shader.h"
#include "camera.h"
#include "Mesh.h"

class Garage
{
public:
    static constexpr float HALF_WIDTH = 2.25f;
    static constexpr float HALF_DEPTH = 3.0f;
    static constexpr float HEIGHT = 2.0f;
    static constexpr float DOOR_HALF_WIDTH = 1.5f;
    static constexpr float DOOR_HEIGHT = 1.85f;
    static constexpr float DOOR_THICKNESS = 0.1f;

    struct Maps
    {
        std::string diffuse;
        std::string arm;
        std::string normal;
    };

    Garage(const Maps& wall, const Maps& ceiling, const Maps& door);

    void draw(Shader& shader, Camera& camera);

private:

    void addQuad(
        const Maps& maps,
        const glm::vec3& a,
        const glm::vec3& b,
        const glm::vec3& c,
        const glm::vec3& d,
        const glm::vec3& normal
    );

    std::vector<std::shared_ptr<Mesh>> m_meshes;

    float envDiffStrength = 1.0f;
    float envReflStrength = 0.0f;
};
