#version 450 core

out vec4 FragColor;

in vec3 crntPos;
in vec3 Normal;
in vec3 color;
in vec2 texCoord;

// Material
uniform sampler2D diffuse0;
uniform int untextured;
uniform int hasDiffuseTexture;
uniform vec3 materialColor;

// Lighting
uniform vec3 lightPos;
uniform vec4 lightColor;
uniform float lightIntensity;
uniform vec3 ambientColor;

// Keep the output in linear HDR space.
void main()
{
    vec3 albedo;

    if (untextured == 1)
    {
        albedo = materialColor;
    }
    else if (hasDiffuseTexture == 1)
    {
        albedo = pow(
            texture(diffuse0, texCoord).rgb,
            vec3(2.2)
        );
    }
    else
        albedo = color;

    vec3 N = normalize(Normal);

    vec3 toLight = lightPos - crntPos;

    float distanceSquared = max(dot(toLight, toLight), 0.01);

    vec3 L = normalize(toLight);

    float NdotL = max(dot(N, L), 0.0);

    vec3 radiance = lightColor.rgb * lightIntensity / distanceSquared;

    // Neutral Lambertian lighting
    vec3 diffuse = (albedo / 3.14159265359) * radiance * NdotL;

    vec3 ambient = ambientColor * albedo;

    vec3 result = diffuse + ambient;

    // No tone mapping or gamma correction here.
    FragColor = vec4(result, 1.0);
}
