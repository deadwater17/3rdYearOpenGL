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
	
	if (iblMode != 0)
	{
		float NdotV = max(dot(N, V), 0.001);
		vec3 R = reflect(-V, N);

		float lum = dot(Cdlin, vec3(0.3, 0.6, 0.1));
		vec3 tint = lum > 0.0 ? Cdlin / lum : vec3(1.0);

		vec3 Cspec0 = mix(specular * 0.08 * mix(vec3(1.0), tint, specularTint), Cdlin, metallic);

		vec3 sheenTerm = sheen * mix(vec3(1.0), tint, sheenTint) * pow(1.0 - NdotV, 5.0);

		vec2 ab = brdfTerm(NdotV, roughness);

		// Diffuse and sheen environment lighting
		Lo = iblDiffuse(N) * (Cdlin + sheenTerm) * (1.0 - metallic) * environmentDiffuseStrength;

		// Specular environment reflections
		Lo += iblSpecular(crntPos, R, roughness) * (Cspec0 * ab.x + ab.y) * environmentReflectionStrength;

		// Clearcoat environment reflections
		float coatRough = mix(0.3, 0.03, clearcoatGloss);
		vec2 cab = brdfTerm(NdotV, coatRough);

		Lo += 0.25 * clearcoat * iblSpecular(crntPos, R, coatRough) * (0.04 * cab.x + cab.y) * environmentReflectionStrength;
	}

	vec3 L = normalize(-lightDirection);

	// Constant sunlight radiance
	vec3 radiance = lightColor.rgb * lightIntensity;

	// Direct lighting
	float shadow = shadowFactor(crntPos, N);

	Lo += shade(N, V, L, radiance, Cdlin) * (1.0 - shadow);

	vec3 c = vec3(1.0) - exp(-Lo * exposure);
	c = pow(c, vec3(1.0 / 2.2));
	FragColor = finalColour(Lo, exposure);
}