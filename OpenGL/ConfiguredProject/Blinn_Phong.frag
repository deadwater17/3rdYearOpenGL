#version 450 core
out vec4 FragColor;

in vec3 crntPos;
in vec3 Normal;
in vec3 color;
in vec2 texCoord;

uniform sampler2D diffuse0;
uniform sampler2D specular0;

uniform vec3  camPos;

// Sun
uniform vec3  sunDir;
uniform vec3  sunColor;       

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

float shadowFactor(vec3 worldPos) { return 1.0; }

vec3 shade(vec3 N, vec3 V, vec3 L, vec3 radiance, vec3 albedo, float ks, float shininess)
{
	float NdotL = max(dot(N, L), 0.0);
	if (NdotL <= 0.0) return vec3(0.0);

	vec3 H = normalize(L + V);                       
	float spec = pow(max(dot(N, H), 0.0), shininess);

	vec3 diffuse  = albedo * NdotL;
	vec3 specular = vec3(ks * spec);                 
	return (diffuse + specular) * radiance;
}

void main()
{
	vec3 albedo = useTexture ? pow(texture(diffuse0, texCoord).rgb, vec3(2.2)) : baseColor;
	float ks = useSpecMap ? texture(specular0, texCoord).r * specStrength : specStrength;

	float alpha = max(roughness * roughness, 0.001);
	float shininess = clamp(2.0 / (alpha * alpha) - 2.0, 1.0, 2048.0);

	vec3 N = normalize(Normal);
	vec3 V = normalize(camPos - crntPos);

	vec3 Lo = ambientColor * albedo;

	Lo += shade(N, V, normalize(sunDir), sunColor, albedo, ks, shininess) * shadowFactor(crntPos);

	vec3 toLight = lightPos - crntPos;
	float d2 = max(dot(toLight, toLight), 0.01);
	vec3 radiance = lightColor.rgb * lightIntensity / d2;
	Lo += shade(N, V, normalize(toLight), radiance, albedo, ks, shininess);

	vec3 c = vec3(1.0) - exp(-Lo * exposure);
	c = pow(c, vec3(1.0 / 2.2));
	FragColor = vec4(c, 1.0);
}
