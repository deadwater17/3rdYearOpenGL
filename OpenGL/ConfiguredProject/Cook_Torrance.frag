#version 450 core
#include "ibl.glsl"

out vec4 FragColor;

in vec3 crntPos;
in vec3 Normal;
in vec3 color;
in vec2 texCoord;

uniform sampler2D diffuse0;
uniform sampler2D specular0;

uniform vec3  camPos;
uniform vec3 lightDirection;
uniform vec4  lightColor;
uniform float lightIntensity;
uniform vec3  ambientColor;
uniform float exposure;

uniform vec3  baseColor;
uniform bool  useTexture;
uniform float metallic;
uniform float roughness;

// Texture material
uniform int  untextured;
uniform vec3 materialColor;

const float PI = 3.14159265359;

uniform float environmentDiffuseStrength;
uniform float environmentReflectionStrength;

uniform sampler2D shadowMap;
uniform mat4 lightSpaceMatrix;

float shadowFactor(vec3 worldPos, vec3 normal)
{
    // Transform world position into light-space
    vec4 lightSpacePos =
        lightSpaceMatrix * vec4(worldPos, 1.0);

    // Perspective divide
    vec3 projCoords = lightSpacePos.xyz /
                      lightSpacePos.w;

    // Transform from [-1, 1] to [0, 1]
    projCoords = projCoords * 0.5 + 0.5;

    // Outside the shadow map: no shadow
    if (projCoords.z > 1.0 ||
        projCoords.x < 0.0 || projCoords.x > 1.0 ||
        projCoords.y < 0.0 || projCoords.y > 1.0)
    {
        return 0.0;
    }

    // Depth stored in shadow map
    float closestDepth =
        texture(shadowMap, projCoords.xy).r;

    float currentDepth = projCoords.z;

    // Slope-dependent bias
    vec3 N = normalize(normal);
    vec3 L = normalize(-lightDirection);

    float bias = max(
        0.0005 * (1.0 - dot(N, L)),
        0.00005
    );

    // Percentage-closer filtering
    float shadow = 0.0;

    vec2 texelSize = 1.0 /
        vec2(textureSize(shadowMap, 0));

    for (int x = -1; x <= 1; x++)
    {
        for (int y = -1; y <= 1; y++)
        {
            float pcfDepth = texture(
                shadowMap,
                projCoords.xy +
                vec2(x, y) * texelSize
            ).r;

            shadow +=
                currentDepth - bias > pcfDepth
                ? 1.0
                : 0.0;
        }
    }

    shadow /= 9.0;

    return shadow;
}

float D_GGX(float NdotH, float a)
{
	float a2 = a * a;
	float d = NdotH * NdotH * (a2 - 1.0) + 1.0;
	return a2 / (PI * d * d);
}

float G_SchlickGGX(float NdotX, float k)
{
	return NdotX / (NdotX * (1.0 - k) + k);
}
float G_Smith(float NdotV, float NdotL, float r)
{
	float k = (r + 1.0) * (r + 1.0) / 8.0;     // k for DIRECT lighting
	return G_SchlickGGX(NdotV, k) * G_SchlickGGX(NdotL, k);
}

vec3 F_Schlick(float cosTheta, vec3 F0)
{
	return F0 + (1.0 - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

vec3 shade(vec3 N, vec3 V, vec3 L, vec3 radiance, vec3 albedo, vec3 F0, float rough)
{
	float NdotL = max(dot(N, L), 0.0);
	if (NdotL <= 0.0) return vec3(0.0);

	float NdotV = max(dot(N, V), 0.0001);
	vec3  H     = normalize(V + L);
	float NdotH = max(dot(N, H), 0.0);
	float HdotV = max(dot(H, V), 0.0);

	float a = rough * rough;                    

	float D = D_GGX(NdotH, a);
	float G = G_Smith(NdotV, NdotL, rough);
	vec3  F = F_Schlick(HdotV, F0);

	vec3 specular = (D * G * F) / (4.0 * NdotV * NdotL + 0.0001);

	vec3 kd = (vec3(1.0) - F) * (1.0 - metallic);

	return (kd * albedo / PI + specular) * radiance * NdotL;
}

void main()
{
	vec3 albedo = (untextured == 1) ? materialColor
            : (useTexture ? pow(texture(diffuse0, texCoord).rgb, vec3(2.2)) : baseColor);

	float rough = clamp(roughness, 0.04, 1.0);  // avoid a singular, sub-pixel highlight

	vec3 F0 = mix(vec3(0.04), albedo, metallic);

	vec3 N = normalize(Normal);
	vec3 V = normalize(camPos - crntPos);

    vec3 Lo = ambientColor * (albedo * (1.0 - metallic));

    if (iblMode != 0)
    {
        float NdotV = max(dot(N, V), 0.001);

        vec3 F = F0 + (max(vec3(1.0 - rough), F0) - F0)
            * pow(1.0 - NdotV, 5.0);

        vec2 ab = brdfTerm(NdotV, rough);

        Lo =
            iblDiffuse(N) * albedo
            * (1.0 - F)
            * (1.0 - metallic)
            * environmentDiffuseStrength

            + iblSpecular(crntPos, reflect(-V, N), rough)
            * (F0 * ab.x + ab.y)
            * environmentReflectionStrength;
    }

	// Directional sunlight
	vec3 L = normalize(-lightDirection);

	// Constant sunlight radiance
	vec3 radiance = lightColor.rgb * lightIntensity;

	// Direct lighting
	float shadow = shadowFactor(crntPos, N);

    Lo += shade(N, V, L, radiance, albedo, F0, rough) * (1.0 - shadow);

	vec3 c = vec3(1.0) - exp(-Lo * exposure);
	c = pow(c, vec3(1.0 / 2.2));
	FragColor = finalColour(Lo, exposure);
}