#include "ibl.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

IBL::IBL()
{
    const float v[] = {
        -1, 1,-1, -1,-1,-1,  1,-1,-1,  1,-1,-1,  1, 1,-1, -1, 1,-1,
        -1,-1, 1, -1,-1,-1, -1, 1,-1, -1, 1,-1, -1, 1, 1, -1,-1, 1,
         1,-1,-1,  1,-1, 1,  1, 1, 1,  1, 1, 1,  1, 1,-1,  1,-1,-1,
        -1,-1, 1, -1, 1, 1,  1, 1, 1,  1, 1, 1,  1,-1, 1, -1,-1, 1,
        -1, 1,-1,  1, 1,-1,  1, 1, 1,  1, 1, 1, -1, 1, 1, -1, 1,-1,
        -1,-1,-1, -1,-1, 1,  1,-1,-1,  1,-1,-1, -1,-1, 1,  1,-1, 1 };

    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);
    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(v), v, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);

    m_irradiance = std::make_unique<Shader>("skybox.vert", "irradiance.frag");

    m_prefilter = std::make_unique<Shader>("skybox.vert", "prefilter.frag");

    m_prefilterBlinnPhong = std::make_unique<Shader>("skybox.vert", "prefilter_blinn_phong.frag");

    // BRDF lookup table, built once (before the FBO gets a depth buffer)
    glGenTextures(1, &m_lut);
    glBindTexture(GL_TEXTURE_2D, m_lut);
    glTexStorage2D(GL_TEXTURE_2D, 1, GL_RG16F, 512, 512);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glGenFramebuffers(1, &m_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_lut, 0);

    Shader lutShader("brdf_lut.vert", "brdf_lut.frag");
    lutShader.Activate();
    GLint vp[4];
    glGetIntegerv(GL_VIEWPORT, vp);
    glViewport(0, 0, 512, 512);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glViewport(vp[0], vp[1], vp[2], vp[3]);

    glGenRenderbuffers(1, &m_depth);
    glBindRenderbuffer(GL_RENDERBUFFER, m_depth);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, 256, 256);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, m_depth);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindVertexArray(0);

    m_capture = createCube(256, 9);
}

GLuint IBL::createCube(int size, int levels)
{
    GLuint id;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_CUBE_MAP, id);
    glTexStorage2D(GL_TEXTURE_CUBE_MAP, levels, GL_RGB16F, size, size);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER,
        levels > 1 ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    return id;
}

void IBL::renderFaces(Shader& shader, GLuint target, int size, int mip)
{
    const glm::mat4 proj = glm::perspective(glm::radians(90.0f), 1.0f, 0.1f, 10.0f);
    const glm::vec3 dir[6] = { {1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1} };
    const glm::vec3 up[6] = { {0,-1,0},{0,-1,0},{0,0,1},{0,0,-1},{0,-1,0},{0,-1,0} };

    glUniformMatrix4fv(glGetUniformLocation(shader.id, "projection"), 1, GL_FALSE, glm::value_ptr(proj));
    glViewport(0, 0, size, size);
    for (int i = 0; i < 6; i++)
    {
        const glm::mat4 view = glm::lookAt(glm::vec3(0), dir[i], up[i]);
        glUniformMatrix4fv(glGetUniformLocation(shader.id, "view"), 1, GL_FALSE, glm::value_ptr(view));
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
            GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, target, mip);
        glDrawArrays(GL_TRIANGLES, 0, 36);
    }
}

void IBL::convolve(GLuint source, Maps& out)
{
    if (!out.irradiance)
    {
        out.irradiance = createCube(32, 1);

        // GGX
        out.prefilter = createCube(128, 5);

        // Blinn-Phong
        out.prefilterBlinnPhong = createCube(128, 5);
    }

    GLint vp[4];
    glGetIntegerv(GL_VIEWPORT, vp);
    glDisable(GL_DEPTH_TEST);
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glBindVertexArray(m_vao);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, source);

    m_irradiance->Activate();
    glUniform1i(glGetUniformLocation(m_irradiance->id, "env"), 0);
    renderFaces(*m_irradiance, out.irradiance, 32, 0);

    m_prefilter->Activate();
    glUniform1i(glGetUniformLocation(m_prefilter->id, "env"), 0);
    for (int mip = 0; mip < 5; mip++)
    {
        glUniform1f(glGetUniformLocation(m_prefilter->id, "roughness"), mip / 4.0f);
        renderFaces(*m_prefilter, out.prefilter, 128 >> mip, mip);
    }

    // Blinn-Phong specular prefilter
    m_prefilterBlinnPhong->Activate();
    glUniform1i( glGetUniformLocation(m_prefilterBlinnPhong->id, "env"), 0);

    for (int mip = 0; mip < 5; mip++)
    {
        glUniform1f( glGetUniformLocation(m_prefilterBlinnPhong->id, "roughness"), mip / 4.0f);

        renderFaces(*m_prefilterBlinnPhong, out.prefilterBlinnPhong, 128 >> mip, mip);
    }

    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
    glBindVertexArray(0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(vp[0], vp[1], vp[2], vp[3]);
    glEnable(GL_DEPTH_TEST);
}

void IBL::buildSky(GLuint skyCubemap) { convolve(skyCubemap, m_sky); }

void IBL::buildProbe(const glm::vec3& position, const DrawScene& drawScene)
{
    m_probePos = position;
    const glm::mat4 proj = glm::perspective(glm::radians(90.0f), 1.0f, 0.05f, 25.0f);
    const glm::vec3 dir[6] = { {1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1} };
    const glm::vec3 up[6] = { {0,-1,0},{0,-1,0},{0,0,1},{0,0,-1},{0,-1,0},{0,-1,0} };

    GLint vp[4];
    glGetIntegerv(GL_VIEWPORT, vp);
    for (int i = 0; i < 6; i++)
    {
        glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
            GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, m_capture, 0);
        glViewport(0, 0, 256, 256);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        drawScene(glm::lookAt(position, position + dir[i], up[i]), proj);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(vp[0], vp[1], vp[2], vp[3]);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, m_capture);
    glGenerateMipmap(GL_TEXTURE_CUBE_MAP);
    convolve(m_capture, m_probe);
}


void IBL::bind(
    Shader& shader,
    int mode,
    bool useBlinnPhongPrefilter
) const
{
    shader.Activate();

    const Maps& m = (mode == 2) ? m_probe : m_sky;

    glUniform1i( glGetUniformLocation(shader.id, "iblMode"), mode);

    glUniform3fv( glGetUniformLocation(shader.id, "probePos"), 1, glm::value_ptr(m_probePos));

    glUniform1i( glGetUniformLocation(shader.id, "prefilterMap"), 6);

    glUniform1i( glGetUniformLocation(shader.id, "irradianceMap"), 7);

    glUniform1i( glGetUniformLocation(shader.id, "brdfLUT"), 8);

    // Select the appropriate prefiltered cubemap.
    GLuint selectedPrefilter = useBlinnPhongPrefilter
        ? m.prefilterBlinnPhong
        : m.prefilter;

    glActiveTexture(GL_TEXTURE6);
    glBindTexture(GL_TEXTURE_CUBE_MAP, selectedPrefilter);

    glActiveTexture(GL_TEXTURE7);
    glBindTexture(GL_TEXTURE_CUBE_MAP, m.irradiance);

    glActiveTexture(GL_TEXTURE8);
    glBindTexture(GL_TEXTURE_2D, m_lut);

    glActiveTexture(GL_TEXTURE0);
}
