#version 450

in vec2 fragUV;
out vec4 fragColor;


// This shader is used to render the environment map.
// The rendered geometry is a simple quad that covers the entire screen, and the shader will sample the input cubemap.

uniform samplerCube equirectangular_map;

uniform mat4 view;
uniform mat4 projection;

void main(){

    vec2 ndc = fragUV * 2.0 - 1.0;
    vec4 clip = vec4(ndc, 1.0, 1.0);

    // View-space ray
    vec4 v = inverse(projection) * clip;
    vec3 dirView = normalize(v.xyz / v.w);

    // World-space ray (rotation only)
    mat3 invViewRot = transpose(mat3(view));
    vec3 dirWorld = normalize(invViewRot * dirView);

    fragColor = texture(equirectangular_map, dirWorld);
}