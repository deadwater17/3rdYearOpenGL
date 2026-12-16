#pragma once

#include <glad/glad.h>

class ShadowMap
{
public:
    static constexpr unsigned int SHADOW_WIDTH = 1024;
    static constexpr unsigned int SHADOW_HEIGHT = 1024;

    ShadowMap();
    ~ShadowMap();

    ShadowMap(const ShadowMap&) = delete;
    ShadowMap& operator=(const ShadowMap&) = delete;

    void BindFace(int face);

    void BindForReading(GLuint textureUnit);

    void Unbind();

    GLuint GetDepthCubemap() const
    {
        return depthCubemap;
    }

private:
    GLuint framebuffer = 0;
    GLuint depthCubemap = 0;
};
