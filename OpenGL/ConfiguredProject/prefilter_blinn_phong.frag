#version 450 core

out vec4 FragColor;
in vec3 texCoords;

uniform samplerCube env;
uniform float roughness;

#include "sampling.glsl"

vec3 sampleBlinnPhong(vec2 xi, vec3 N, float rough)
{
    // Match the roughness-to-shininess conversion
    // used in Blinn_Phong.frag.
    float alpha = max(rough * rough, 0.001);

    float shininess = clamp(
        2.0 / (alpha * alpha) - 2.0,
        1.0,
        2048.0
    );

    float phi = 2.0 * PI_S * xi.x;

    // Importance sample the Blinn-Phong
    // halfway-vector distribution.
    float cosTheta = pow(
        1.0 - xi.y,
        1.0 / (shininess + 1.0)
    );

    float sinTheta = sqrt(max(1.0 - cosTheta * cosTheta, 0.0));

    vec3 H = vec3(
        sinTheta * cos(phi),
        sinTheta * sin(phi),
        cosTheta
    );

    return toWorld(H, N);
}

void main()
{
    vec3 N = normalize(texCoords);

    if (roughness <= 0.001)
    {
        FragColor = vec4(textureLod(env, N, 0.0).rgb, 1.0);
        return;
    }

    vec3 sum = vec3(0.0);
    float weight = 0.0;

    const uint n = 512u;

    for (uint i = 0u; i < n; i++)
    {
        vec2 xi = hammersley(i, n);

        vec3 H = sampleBlinnPhong(xi, N, roughness);

        // Assume V = N for the prefilter.
        vec3 L = reflect(-N, H);

        float NdotL = max(dot(N, L), 0.0);

        if (NdotL <= 0.0)
            continue;

        float NdotH = max(dot(N, H), 0.0);

        float alpha = max(roughness * roughness, 0.001);

        float shininess = clamp(
            2.0 / (alpha * alpha) - 2.0,
            1.0,
            2048.0
        );

        // Blinn-Phong halfway-vector PDF,
        // converted into the reflected light direction PDF.
        float pdfH =
            ((shininess + 1.0) / (2.0 * PI_S)) *
            pow(NdotH, shininess);

        float pdf = pdfH / max(4.0 * NdotH, 0.0001);

        sum += sampleEnv(env, L, pdf, n) * NdotL;

        weight += NdotL;
    }

    FragColor = vec4(sum / max(weight, 0.0001), 1.0);
}
