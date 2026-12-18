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

// Directional light
uniform vec3 lightDirection;
uniform vec4  lightColor;
uniform float lightIntensity;

uniform vec3  ambientColor;
uniform float exposure;

uniform vec3  baseColor;
uniform bool  useTexture;    
uniform bool  useSpecMap;    
uniform float roughness;     
uniform float specStrength;  

// Texture material
uniform int  untextured;
uniform vec3 materialColor;

uniform float environmentDiffuseStrength;
uniform float environmentReflectionStrength;

const float PI = 3.14159265359;
uniform bool blinnNormalised;

uniform sampler2D shadowMap;
uniform mat4 lightSpaceMatrix;

float shadowFactor(vec3 worldPos, vec3 normal)
{
    vec4 lightSpacePos =
        lightSpaceMatrix * vec4(worldPos, 1.0);

    vec3 projCoords =
        lightSpacePos.xyz / lightSpacePos.w;

    // Convert from NDC [-1, 1] to texture coordinates [0, 1].
    projCoords = projCoords * 0.5 + 0.5;

    // Outside the light's projection: no shadow.
    if (projCoords.z < 0.0 || projCoords.z > 1.0 ||
        projCoords.x < 0.0 || projCoords.x > 1.0 ||
        projCoords.y < 0.0 || projCoords.y > 1.0)
    {
        return 0.0;
    }

    vec3 N = normalize(normal);
    vec3 L = normalize(-lightDirection);

    float NdotL = max(dot(N, L), 0.0);

    float bias = max(
        0.0005 * (1.0 - NdotL),
        0.00005
    );

    vec2 texelSize =
        1.0 / vec2(textureSize(shadowMap, 0));

    float shadow = 0.0;

    for (int x = -1; x <= 1; x++)
    {
        for (int y = -1; y <= 1; y++)
        {
            float closestDepth = texture(
                shadowMap,
                projCoords.xy + vec2(x, y) * texelSize
            ).r;

            shadow +=
                (projCoords.z - bias > closestDepth)
                ? 1.0
                : 0.0;
        }
    }

    return shadow / 9.0;
}

vec3 shade(vec3 N, vec3 V, vec3 L, vec3 radiance, vec3 albedo, float ks, float shininess)
{
	float NdotL = max(dot(N, L), 0.0);
	if (NdotL <= 0.0) return vec3(0.0);

	vec3 H = normalize(L + V);
	float spec = pow(max(dot(N, H), 0.0), shininess);

	if (blinnNormalised)
	{
		vec3 diffuse  = albedo / PI;
		vec3 specular = vec3(ks * (shininess + 8.0) / (8.0 * PI) * spec);
		return (diffuse + specular) * radiance * NdotL;
	}
	// Classic: no normalisation, spec not scaled by N.L
	return (albedo * NdotL + vec3(ks * spec)) * radiance;
}


void main()
{
    vec3 albedo = (untextured == 1)
        ? materialColor
        : (useTexture
            ? pow(texture(diffuse0, texCoord).rgb, vec3(2.2))
            : baseColor);

    float ks = useSpecMap
        ? texture(specular0, texCoord).r * specStrength
        : specStrength;

    float alpha = max(roughness * roughness, 0.001);

    float shininess = clamp
    (
        2.0 / (alpha * alpha) - 2.0,
        1.0,
        2048.0
    );

    vec3 N = normalize(Normal);
    vec3 V = normalize(camPos - crntPos);

    vec3 Lo = ambientColor * albedo;
    if (iblMode != 0)
    {
            Lo = iblDiffuse(N) * albedo * environmentDiffuseStrength + 
            iblSpecular(crntPos, reflect(-V, N), roughness) * ks * environmentReflectionStrength;
    }

       // Directional sunlight
    vec3 L = normalize(-lightDirection);

    // Constant sunlight radiance
    vec3 radiance = lightColor.rgb * lightIntensity;

    // Direct lighting
    float shadow = shadowFactor(crntPos, N);

    Lo += shade(N, V, L, radiance, albedo, ks, shininess) * (1.0 - shadow);

    FragColor = finalColour(Lo, exposure);
}

