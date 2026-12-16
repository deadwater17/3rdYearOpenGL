#version 450 core
out vec4 FragColor;

in vec3 crntPos;
in vec3 Normal;
in vec3 color;
in vec2 texCoord;

uniform sampler2D diffuse0;
uniform sampler2D specular0;

uniform vec3  camPos;

// Point light
uniform vec3  lightPos;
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

const float PI = 3.14159265359;
uniform bool blinnNormalised;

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

    float shininess = clamp(
        2.0 / (alpha * alpha) - 2.0,
        1.0,
        2048.0
    );

    vec3 N = normalize(Normal);
    vec3 V = normalize(camPos - crntPos);

    vec3 Lo = ambientColor * albedo;

    vec3 toLight = lightPos - crntPos;

    float d2 = max(dot(toLight, toLight), 0.01);

    vec3 L = normalize(toLight);

    vec3 radiance =
        lightColor.rgb * lightIntensity / d2;

    float shadow = shadowFactor(crntPos, N);

    float visibility = 1.0 - shadow;

    Lo += shade(N, V, L, radiance, albedo, ks, shininess) * visibility;

    Lo += envReflection(N, V, vec3(0.04), roughness);

    vec3 c = vec3(1.0) - exp(-Lo * exposure);

    c = pow(c, vec3(1.0 / 2.2));

    FragColor = vec4(c, 1.0);
}

