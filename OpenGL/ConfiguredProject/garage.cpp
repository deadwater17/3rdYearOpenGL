
#include "garage.h"

#include <vector>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

static const float TILE_SIZE = 2.0f;

Garage::Garage(const Maps& wall, const Maps& ceiling, const Maps& door)
{
    // Left wall
    addQuad(
        wall,
        glm::vec3(-HALF_WIDTH, 0.0f, HALF_DEPTH),
        glm::vec3(-HALF_WIDTH, 0.0f, -HALF_DEPTH),
        glm::vec3(-HALF_WIDTH, HEIGHT, -HALF_DEPTH),
        glm::vec3(-HALF_WIDTH, HEIGHT, HALF_DEPTH),
        glm::vec3(1.0f, 0.0f, 0.0f)
    );

    // Right wall
    addQuad(
        wall,
        glm::vec3(HALF_WIDTH, 0.0f, -HALF_DEPTH),
        glm::vec3(HALF_WIDTH, 0.0f, HALF_DEPTH),
        glm::vec3(HALF_WIDTH, HEIGHT, HALF_DEPTH),
        glm::vec3(HALF_WIDTH, HEIGHT, -HALF_DEPTH),
        glm::vec3(-1.0f, 0.0f, 0.0f)
    );

    // Back wall
    addQuad(
        wall,
        glm::vec3(HALF_WIDTH, 0.0f, -HALF_DEPTH),
        glm::vec3(-HALF_WIDTH, 0.0f, -HALF_DEPTH),
        glm::vec3(-HALF_WIDTH, HEIGHT, -HALF_DEPTH),
        glm::vec3(HALF_WIDTH, HEIGHT, -HALF_DEPTH),
        glm::vec3(0.0f, 0.0f, 1.0f)
    );

    // Ceiling
    addQuad(
        ceiling,
        glm::vec3(-HALF_WIDTH, HEIGHT, -HALF_DEPTH),
        glm::vec3(HALF_WIDTH, HEIGHT, -HALF_DEPTH),
        glm::vec3(HALF_WIDTH, HEIGHT, HALF_DEPTH),
        glm::vec3(-HALF_WIDTH, HEIGHT, HALF_DEPTH),
        glm::vec3(0.0f, -1.0f, 0.0f)
    );

    // Garage door slab
    const float DOOR_THICKNESS = 0.08f;
    const float doorBottomY = DOOR_HEIGHT - DOOR_THICKNESS;
    const float doorBackZ = HALF_DEPTH - 1.5f;
    const float doorFrontZ = HALF_DEPTH;

    // Door bottom face (facing down)
    addQuad(
        door,
        glm::vec3(-DOOR_HALF_WIDTH, doorBottomY, doorBackZ),
        glm::vec3(DOOR_HALF_WIDTH, doorBottomY, doorBackZ),
        glm::vec3(DOOR_HALF_WIDTH, doorBottomY, doorFrontZ),
        glm::vec3(-DOOR_HALF_WIDTH, doorBottomY, doorFrontZ),
        glm::vec3(0.0f, -1.0f, 0.0f)
    );

    // Door top face (facing up)
    addQuad(
        door,
        glm::vec3(-DOOR_HALF_WIDTH, DOOR_HEIGHT, doorFrontZ),
        glm::vec3(DOOR_HALF_WIDTH, DOOR_HEIGHT, doorFrontZ),
        glm::vec3(DOOR_HALF_WIDTH, DOOR_HEIGHT, doorBackZ),
        glm::vec3(-DOOR_HALF_WIDTH, DOOR_HEIGHT, doorBackZ),
        glm::vec3(0.0f, 1.0f, 0.0f)
    );

    // Door front edge (+Z)
    addQuad(
        door,
        glm::vec3(-DOOR_HALF_WIDTH, doorBottomY, doorFrontZ),
        glm::vec3(DOOR_HALF_WIDTH, doorBottomY, doorFrontZ),
        glm::vec3(DOOR_HALF_WIDTH, DOOR_HEIGHT, doorFrontZ),
        glm::vec3(-DOOR_HALF_WIDTH, DOOR_HEIGHT, doorFrontZ),
        glm::vec3(0.0f, 0.0f, 1.0f)
    );

    // Door back edge (-Z)
    addQuad(
        door,
        glm::vec3(DOOR_HALF_WIDTH, doorBottomY, doorBackZ),
        glm::vec3(-DOOR_HALF_WIDTH, doorBottomY, doorBackZ),
        glm::vec3(-DOOR_HALF_WIDTH, DOOR_HEIGHT, doorBackZ),
        glm::vec3(DOOR_HALF_WIDTH, DOOR_HEIGHT, doorBackZ),
        glm::vec3(0.0f, 0.0f, -1.0f)
    );

    // Door left edge (-X)
    addQuad(
        door,
        glm::vec3(-DOOR_HALF_WIDTH, doorBottomY, doorFrontZ),
        glm::vec3(-DOOR_HALF_WIDTH, doorBottomY, doorBackZ),
        glm::vec3(-DOOR_HALF_WIDTH, DOOR_HEIGHT, doorBackZ),
        glm::vec3(-DOOR_HALF_WIDTH, DOOR_HEIGHT, doorFrontZ),
        glm::vec3(-1.0f, 0.0f, 0.0f)
    );

    // Door right edge (+X)
    addQuad(
        door,
        glm::vec3(DOOR_HALF_WIDTH, doorBottomY, doorBackZ),
        glm::vec3(DOOR_HALF_WIDTH, doorBottomY, doorFrontZ),
        glm::vec3(DOOR_HALF_WIDTH, DOOR_HEIGHT, doorFrontZ),
        glm::vec3(DOOR_HALF_WIDTH, DOOR_HEIGHT, doorBackZ),
        glm::vec3(1.0f, 0.0f, 0.0f)
    );
}


void Garage::addQuad(
    const Maps& maps,
    const glm::vec3& a,
    const glm::vec3& b,
    const glm::vec3& c,
    const glm::vec3& d,
    const glm::vec3& normal)
{
    const float u = glm::length(b - a) / TILE_SIZE;
    const float v = glm::length(d - a) / TILE_SIZE;

    const glm::vec3 white(1.0f);

    std::vector<Vertex> vertices =
    {
        Vertex{ a, normal, white, glm::vec2(0.0f, 0.0f) },
        Vertex{ b, normal, white, glm::vec2(u, 0.0f) },
        Vertex{ c, normal, white, glm::vec2(u, v) },
        Vertex{ d, normal, white, glm::vec2(0.0f, v) }
    };

    std::vector<GLuint> indices =
    {
        0, 1, 2,
        0, 2, 3
    };

    // Load the three material textures
    std::vector<Texture> textures;

    textures.emplace_back(maps.arm, "arm");
    textures.emplace_back(maps.diffuse, "diffuse");
    textures.emplace_back(maps.normal, "normal");

    // Create mesh
    m_meshes.push_back(
        std::make_shared<Mesh>(vertices, indices, textures)
    );
}

void Garage::draw(Shader& shader, Camera& camera)
{
    shader.Activate();

    glUniformMatrix4fv(glGetUniformLocation(shader.id, "camMatrix"), 1, GL_FALSE, glm::value_ptr(camera.cameraMatrix));

    // Garage uses an identity model matrix
    glm::mat4 model = glm::mat4(1.0f);

    glUniformMatrix4fv(
        glGetUniformLocation(shader.id, "model"),
        1,
        GL_FALSE,
        glm::value_ptr(model)
    );

    glUniform1f(
        glGetUniformLocation(shader.id, "environmentDiffuseStrength"),
        envDiffStrength
    );

    glUniform1f(
        glGetUniformLocation(shader.id, "environmentReflectionStrength"),
        envReflStrength
    );

    for (const auto& mesh : m_meshes)
    {
        mesh->draw(shader, camera);
    }
}

