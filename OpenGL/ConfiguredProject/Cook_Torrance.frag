#version 450 core

out vec4 FragColor;

in vec3 crntPos;
in vec3 Normal;
in vec3 color;
in vec2 texCoord;

uniform sampler2D diffuse0;
uniform sampler2D specular0;

uniform vec3  camPos;
uniform vec3  lightPos;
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

uniform samplerCube shadowCubemap;
uniform float farPlane;

uniform samplerCube envMap;
uniform float envStrength;

vec3 envReflection(vec3 N, vec3 V, vec3 F0, float rough)
{
    float lod = rough * float(textureQueryLevels(envMap) - 1); // rougher = blurrier
    vec3 env = textureLod(envMap, reflect(-V, N), lod).rgb;
    float NdotV = max(dot(N, V), 0.0);
    vec3 F = F0 + (max(vec3(1.0 - rough), F0) - F0) * pow(1.0 - NdotV, 5.0);
    return env * F * envStrength;
}

float shadowFactor(vec3 worldPos, vec3 normal)
{
    vec3 fragToLight = worldPos - lightPos;

    // Distance from light to current fragment
    float currentDepth = length(fragToLight);

    // Distance stored in depth cubemap
    float closestDepth =
        texture(shadowCubemap, fragToLight).r * farPlane;

    // Reduce shadow acne
    vec3 lightDir = normalize(lightPos - worldPos);

    float bias = max(
        0.05 * (1.0 - max(dot(normalize(normal), lightDir), 0.0)),
        0.005
    );

    // 1 = blocked, 0 = illuminated
    return currentDepth - bias > closestDepth
        ? 1.0
        : 0.0;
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

    vec3 Lo = ambientColor * (albedo * (1.0 - metallic) + F0 * (1.0 - rough));

    vec3 toLight = lightPos - crntPos;

    float d2 = max(dot(toLight, toLight), 0.01);

    vec3 radiance = lightColor.rgb * lightIntensity / d2;

    float shadow = shadowFactor(crntPos, N);

    float visibility = 1.0 - shadow;

    Lo += shade( N, V, normalize(toLight), radiance, albedo, F0, rough) * visibility;

    Lo += envReflection(N, V, F0, rough);

	vec3 c = vec3(1.0) - exp(-Lo * exposure);
	c = pow(c, vec3(1.0 / 2.2));
	FragColor = vec4(c, 1.0);
}