#version 450 core
out vec4 FragColor;
in vec3 texCoords;
uniform samplerCube env;
#include "sampling.glsl"

void main()
{
    vec3 N = normalize(texCoords);
    vec3 sum = vec3(0);
    const uint n = 512u;
    for (uint i = 0u; i < n; i++)
    {
        vec2 xi = hammersley(i, n);
        float phi = 2.0 * PI_S * xi.x;
        float c = sqrt(1.0 - xi.y), s = sqrt(xi.y);      // cosine-weighted
        vec3 L = toWorld(vec3(s * cos(phi), s * sin(phi), c), N);
        sum += sampleEnv(env, L, c / PI_S, n);
    }
    FragColor = vec4(sum / float(n), 1.0);
}