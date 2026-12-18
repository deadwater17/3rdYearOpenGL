#version 450 core
out vec2 FragColor;
in vec2 uv;
#include "sampling.glsl"

void main()
{
    float NdotV = max(uv.x, 0.001), rough = uv.y;
    vec3 N = vec3(0, 0, 1), V = vec3(sqrt(1.0 - NdotV * NdotV), 0, NdotV);
    float k = rough * rough / 2.0;
    vec2 sum = vec2(0);
    const uint n = 1024u;
    for (uint i = 0u; i < n; i++)
    {
        vec3 H = sampleGGX(hammersley(i, n), N, rough);
        vec3 L = reflect(-V, H);
        float NdotL = L.z, NdotH = max(H.z, 0.0001), VdotH = max(dot(V, H), 0.0);
        if (NdotL <= 0.0) continue;

        float G = (NdotV / (NdotV * (1.0 - k) + k)) * (NdotL / (NdotL * (1.0 - k) + k));
        float vis = G * VdotH / (NdotH * NdotV);
        float Fc = pow(1.0 - VdotH, 5.0);
        sum += vec2((1.0 - Fc) * vis, Fc * vis);
    }
    FragColor = sum / float(n);
}