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
uniform float subsurface;
uniform float specular;        
uniform float specularTint;
uniform float sheen;
uniform float sheenTint;
uniform float clearcoat;
uniform float clearcoatGloss;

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

float sqr(float x) { return x * x; }

float SchlickFresnel(float u)
{
	float m = clamp(1.0 - u, 0.0, 1.0);
	float m2 = m * m;
	return m2 * m2 * m;                       
}

float GTR1(float NdotH, float a)
{
	if (a >= 1.0) return 1.0 / PI;
	float a2 = a * a;
	float t = 1.0 + (a2 - 1.0) * NdotH * NdotH;
	return (a2 - 1.0) / (PI * log(a2) * t);
}

float GTR2(float NdotH, float a)
{
	float a2 = a * a;
	float t = 1.0 + (a2 - 1.0) * NdotH * NdotH;
	return a2 / (PI * t * t);
}


float smithG_GGX(float NdotV, float alphaG)
{
	float a = alphaG * alphaG;
	float b = NdotV * NdotV;
	return 1.0 / (NdotV + sqrt(a + b - a * b));
}

vec3 shade(vec3 N, vec3 V, vec3 L, vec3 radiance, vec3 Cdlin)
{
	float NdotL = dot(N, L);
	float NdotV = dot(N, V);
	if (NdotL <= 0.0 || NdotV <= 0.0) return vec3(0.0);

	vec3  H     = normalize(L + V);
	float NdotH = dot(N, H);
	float LdotH = dot(L, H);

	float Cdlum = 0.3 * Cdlin.r + 0.6 * Cdlin.g + 0.1 * Cdlin.b;
	vec3  Ctint = Cdlum > 0.0 ? Cdlin / Cdlum : vec3(1.0);
	vec3  Cspec0 = mix(specular * 0.08 * mix(vec3(1.0), Ctint, specularTint), Cdlin, metallic);
	vec3  Csheen = mix(vec3(1.0), Ctint, sheenTint);

	float FL = SchlickFresnel(NdotL);
	float FV = SchlickFresnel(NdotV);
	float Fd90 = 0.5 + 2.0 * LdotH * LdotH * roughness;
	float Fd = mix(1.0, Fd90, FL) * mix(1.0, Fd90, FV);

	float Fss90 = LdotH * LdotH * roughness;
	float Fss = mix(1.0, Fss90, FL) * mix(1.0, Fss90, FV);
	float ss = 1.25 * (Fss * (1.0 / (NdotL + NdotV) - 0.5) + 0.5);

	float FH = SchlickFresnel(LdotH);
	vec3 Fsheen = FH * sheen * Csheen;

	float a = max(0.001, sqr(roughness));
	float Ds = GTR2(NdotH, a);
	vec3  Fs = mix(Cspec0, vec3(1.0), FH);
	float roughg = sqr(roughness * 0.5 + 0.5);  // Disney's remap to reduce hot highlights
	float Gs = smithG_GGX(NdotL, roughg) * smithG_GGX(NdotV, roughg);

	float Dr = GTR1(NdotH, mix(0.1, 0.001, clearcoatGloss));
	float Fr = mix(0.04, 1.0, FH);
	float Gr = smithG_GGX(NdotL, 0.25) * smithG_GGX(NdotV, 0.25);

	vec3 brdf = ((1.0 / PI) * mix(Fd, ss, subsurface) * Cdlin + Fsheen) * (1.0 - metallic)
	          + Gs * Fs * Ds
	          + vec3(0.25 * clearcoat * Gr * Fr * Dr);

	return brdf * radiance * NdotL;
}

void main()
{
	vec3 Cdlin = (untextured == 1) ? materialColor
            : (useTexture ? pow(texture(diffuse0, texCoord).rgb, vec3(2.2)) : baseColor);

	vec3 N = normalize(Normal);
	vec3 V = normalize(camPos - crntPos);

	vec3 F0 = mix(vec3(0.04), Cdlin, metallic);
	
	vec3 Lo = ambientColor * (Cdlin * (1.0 - metallic) + F0 * (1.0 - roughness));

	vec3 toLight = lightPos - crntPos;

	float d2 = max(dot(toLight, toLight), 0.01);

	vec3 radiance = lightColor.rgb * lightIntensity / d2;

	float shadow = shadowFactor(crntPos, N);

	float visibility = 1.0 - shadow;

	Lo += shade( N, V, normalize(toLight), radiance, Cdlin) * visibility;

	Lo += envReflection(N, V, F0, roughness) + 0.25 * clearcoat * envReflection(N, V, vec3(0.04), 0.0);

	vec3 c = vec3(1.0) - exp(-Lo * exposure);
	c = pow(c, vec3(1.0 / 2.2));
	FragColor = vec4(c, 1.0);
}