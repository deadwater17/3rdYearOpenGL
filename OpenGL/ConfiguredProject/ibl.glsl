uniform int iblMode;
uniform bool linearOutput;
uniform samplerCube irradianceMap;
uniform samplerCube prefilterMap;
uniform sampler2D brdfLUT;
uniform vec3 probePos;

vec3 iblDiffuse(vec3 N) { return texture(irradianceMap, N).rgb; }

vec3 iblSpecular(vec3 P, vec3 R, float rough)
{
    if (iblMode == 2)   // box projection so reflections line up with the garage walls
    {
        vec3 t = max((vec3(2.25, 2.0, 3.0) - P) / R, (vec3(-2.25, 0.0, -3.0) - P) / R);
        R = P + R * min(t.x, min(t.y, t.z)) - probePos;
    }
    return textureLod(prefilterMap, R, rough * 4.0).rgb;
}

vec2 brdfTerm(float NdotV, float rough) { return texture(brdfLUT, vec2(NdotV, rough)).rg; }

vec4 finalColour(vec3 Lo, float exposureValue)
{
    if (linearOutput) return vec4(Lo, 1.0);   // probe capture stays HDR
    return vec4(pow(vec3(1.0) - exp(-Lo * exposureValue), vec3(1.0 / 2.2)), 1.0);
}