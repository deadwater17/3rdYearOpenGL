
#include "Mesh.h"

Mesh::Mesh(
    std::vector<Vertex>& vertices,
    std::vector<GLuint>& indices,
    std::vector<Texture>& textures)
{
    Mesh::vertices = vertices;
    Mesh::indices = indices;
    Mesh::textures = textures;

    VAO.Bind();

    VBO VBO(vertices);
    EBO EBO(indices);

    // Position coordinates
    VAO.LinkAttrib(VBO, 0, 3, GL_FLOAT, sizeof(Vertex), (void*)0);

    // Normals
    VAO.LinkAttrib(VBO, 1, 3, GL_FLOAT, sizeof(Vertex),
        (void*)(3 * sizeof(float)));

    // Colours
    VAO.LinkAttrib(VBO, 2, 3, GL_FLOAT, sizeof(Vertex),
        (void*)(6 * sizeof(float)));

    // Texture coordinates
    VAO.LinkAttrib(VBO, 3, 2, GL_FLOAT, sizeof(Vertex),
        (void*)(9 * sizeof(float)));

    // Unbind objects
    VAO.Unbind();
    VBO.Unbind();
    EBO.Unbind();
}


void Mesh::draw(Shader& shader, Camera& camera)
{
    // Activate shader
    shader.Activate();

    // Bind VAO
    VAO.Bind();

    // Texture counters
    unsigned int numDiffuse = 0;
    unsigned int numARM = 0;
    unsigned int numNormal = 0;

    // Texture unit counter
    unsigned int textureUnit = 0;

    for (unsigned int i = 0; i < textures.size(); i++)
    {
        std::string num;
        std::string type = textures[i].type;

        // Identify texture type
        if (type == "diffuse")
        {
            num = std::to_string(numDiffuse++);
        }
        else if (type == "arm")
        {
            num = std::to_string(numARM++);
        }
        else if (type == "normal")
        {
            num = std::to_string(numNormal++);
        }
        else
        {
            continue;
        }

        // Activate texture unit
        glActiveTexture(GL_TEXTURE0 + textureUnit);

        std::string uniform = type + num;

        glUniform1i(
            glGetUniformLocation(shader.id, uniform.c_str()),
            textureUnit
        );

        // Bind texture
        textures[i].bind();

        textureUnit++;
    }

    // Reset active texture unit
    glActiveTexture(GL_TEXTURE0);

    // Camera position
    glUniform3f(
        glGetUniformLocation(shader.id, "camPos"),
        camera.Position.x,
        camera.Position.y,
        camera.Position.z
    );

    // Camera matrix
    camera.Matrix(shader, "camMatrix");

    // Draw mesh
    glDrawElements(
        GL_TRIANGLES,
        static_cast<GLsizei>(indices.size()),
        GL_UNSIGNED_INT,
        0
    );
}
