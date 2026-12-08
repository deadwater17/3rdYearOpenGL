#version 450 core
out vec4 FragColor;

in vec3 texCoords;

uniform sampler2D equirectMap;

const vec2 invAtan = vec2(0.1591, 0.3183);   // 1/(2*pi), 1/pi

vec2 SampleSphericalMap(vec3 v)
{
	vec2 uv = vec2(atan(v.z, v.x), asin(v.y));
	uv *= invAtan;
	uv += 0.5;
	return uv;
}

void main()
{
	// Stay in linear HDR here; tone mapping happens when the sky is displayed
	vec3 color = texture(equirectMap, SampleSphericalMap(normalize(texCoords))).rgb;
	FragColor = vec4(color, 1.0);
}