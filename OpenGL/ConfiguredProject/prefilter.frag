#version 450 core

#include "sampling.glsl"

out vec4 FragColor;
in vec3 texCoords;
uniform samplerCube env;
uniform float roughness;

void main()
{
    vec3 N = normalize(texCoords);
    if (roughness == 0.0) { FragColor = vec4(textureLod(env, N, 0.0).rgb, 1.0); return; }

    vec3 sum = vec3(0);
    float weight = 0.0;
    const uint n = 512u;
    for (uint i = 0u; i < n; i++)
    {
        vec3 H = sampleGGX(hammersley(i, n), N, roughness);
        vec3 L = reflect(-N, H);
        float NdotL = dot(N, L);
        if (NdotL <= 0.0) continue;

        float NdotH = max(dot(N, H), 0.0);
        float a2 = pow(roughness, 4.0);
        float d = NdotH * NdotH * (a2 - 1.0) + 1.0;
        float pdf = a2 / (PI_S * d * d) * 0.25;
        sum += sampleEnv(env, L, pdf, n) * NdotL;
        weight += NdotL;
    }
    FragColor = vec4(sum / weight, 1.0);
}