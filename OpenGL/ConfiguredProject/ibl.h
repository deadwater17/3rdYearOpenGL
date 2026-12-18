#pragma once
#pragma once
#include <functional>
#include <memory>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include "shader.h"

class IBL
{
public:
    using DrawScene = std::function<void(const glm::mat4&, const glm::mat4&)>;

    IBL();
    void buildSky(GLuint skyCubemap);
    void buildProbe(const glm::vec3& position, const DrawScene& drawScene);
    void bind( Shader& shader, int mode, bool useBlinnPhongPrefilter = false) const;

private:
    struct Maps
    {
        GLuint irradiance = 0;
        // GGX prefilter for Cook-Torrance and Disney
        GLuint prefilter = 0;
        // Blinn-Phong's prefilter
        GLuint prefilterBlinnPhong = 0;
    };

    void convolve(GLuint source, Maps& out);
    void renderFaces(Shader& shader, GLuint target, int size, int mip);
    static GLuint createCube(int size, int levels);

    std::unique_ptr<Shader> m_irradiance;
    std::unique_ptr<Shader> m_prefilter;
    std::unique_ptr<Shader> m_prefilterBlinnPhong;

    Maps m_sky, m_probe;
    GLuint m_lut = 0, m_capture = 0, m_fbo = 0, m_depth = 0, m_vao = 0, m_vbo = 0;
    glm::vec3 m_probePos{ 0.0f };
};