#pragma once

#include <glad/glad.h>

class ShadowMap
{
public:
    static constexpr unsigned int SHADOW_WIDTH = 2048;
    static constexpr unsigned int SHADOW_HEIGHT = 2048;

    ShadowMap();
    ~ShadowMap();

    ShadowMap(const ShadowMap&) = delete;
    ShadowMap& operator=(const ShadowMap&) = delete;

    void BindForWriting();
    void BindForReading(GLuint textureUnit);
    void Unbind();

    GLuint GetDepthTexture() const
    {
        return depthTexture;
    }

private:
    GLuint framebuffer = 0;
    GLuint depthTexture = 0;
};
