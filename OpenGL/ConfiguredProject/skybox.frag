#version 330 core
out vec4 FragColor;

in vec3 texCoords;

uniform samplerCube skybox;
uniform float exposure;

void main()
{
	vec3 color = texture(skybox, normalize(texCoords)).rgb;

	// Tone map, then gamma correct
	color = vec3(1.0) - exp(-color * exposure);
	color = pow(color, vec3(1.0 / 2.2));

	FragColor = vec4(color, 1.0);
}