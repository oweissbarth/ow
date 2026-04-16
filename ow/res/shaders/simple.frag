#version 450
 
in vec3 fragPosition;
in vec3 fragNormal;

layout(std140, binding = 0) uniform FrameData {
    mat4 viewMatrix;
    mat4 projectionMatrix;

    vec4 cameraPosition; // padded
};

uniform vec3 albedo;
uniform float roughness;
uniform float metallic;
uniform vec3 emission;

layout(binding = 0) uniform samplerCube irradianceMap;
layout(binding = 1) uniform samplerCube prefilteredEnvMap;
layout(binding = 2) uniform sampler2D brdfLUT;

out vec4 fragColor;



vec3 pbr(vec3 N, vec3 V, vec3 albedo, float roughness, float metallic, vec3 WorldPos, vec3 lightPosition, vec3 lightColor);

const vec2 invAtan = vec2(0.1591, 0.3183);
vec2 SampleSphericalMap(vec3 direction)
{
    vec2 uv = vec2(atan(direction.z, direction.x), asin(direction.y));
    uv *= invAtan;
    uv += 0.5;
    return uv;
}

void main()
{
    vec3 viewPosition = cameraPosition.xyz;

    //8152.711959882338
    vec3 lightColor = vec3(0,0,0);//vec3(8152.711959882338, 8152.711959882338, 8152.711959882338);
    //vec3 lightColor = vec3(150.0, 150.0, 150.0);
    vec3 lightPosition = vec3(5.0, 5.0, 0.0);

    vec3 N = normalize(fragNormal);
    vec3 lightDirection = normalize(lightPosition - fragPosition);
    vec3 V = normalize(viewPosition - fragPosition);

    vec3 radiance = pbr(N, V, albedo, roughness, metallic, fragPosition, lightPosition, lightColor);
    radiance += emission;

    fragColor = vec4(radiance, 1.0);
}