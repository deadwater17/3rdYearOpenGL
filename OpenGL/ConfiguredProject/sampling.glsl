const float PI_S = 3.14159265359;

vec2 hammersley(uint i, uint n)
{
    return vec2(float(i) / float(n), float(bitfieldReverse(i)) * 2.3283064365386963e-10);
}

vec3 toWorld(vec3 h, vec3 N)
{
    vec3 up = abs(N.z) < 0.999 ? vec3(0, 0, 1) : vec3(1, 0, 0);
    vec3 T = normalize(cross(up, N));
    return T * h.x + cross(N, T) * h.y + N * h.z;
}

vec3 sampleGGX(vec2 xi, vec3 N, float rough)
{
    float a = rough * rough;
    float phi = 2.0 * PI_S * xi.x;
    float c = sqrt((1.0 - xi.y) / (1.0 + (a * a - 1.0) * xi.y));
    float s = sqrt(1.0 - c * c);
    return toWorld(vec3(s * cos(phi), s * sin(phi), c), N);
}

// Read a blurrier source mip for unlikely samples, which reduces fireflies
vec3 sampleEnv(samplerCube env, vec3 dir, float pdf, uint n)
{
    float size = float(textureSize(env, 0).x);
    float texel = 4.0 * PI_S / (6.0 * size * size);
    float solid = 1.0 / (float(n) * pdf + 0.0001);
    float lod = max(0.5 * log2(solid / texel) + 1.0, 0.0);
    return min(textureLod(env, dir, lod).rgb, vec3(50.0));   // clamps the very bright sun
}