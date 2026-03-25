#version 450

// This shader is used to filter a cubemap.
// It will be used 6 times to filter each face of the cubemap.
// The rendered geometry is a simple quad that covers the entire screen, and the shader will sample the input cubemap using the view direction corresponding to each face of the cubemap.
// The filter function is a user provided function that takes the normal the filtered color.

in vec2 fragUV;
out vec4 fragColor;

uniform int face_index;
uniform sampler2D equirectangular_map;

vec2 to_equirectangular(vec3 dir){
    float phi = atan(dir.z, dir.x);
    float theta = asin(dir.y);
    return vec2((phi + PI) / (2.0 * PI), (theta + PI / 2.0) / PI);
}

vec3 filter(vec3 normal){
    vec2 uv = to_equirectangular(normal);
    return texture(equirectangular_map, uv).rgb;
}

vec3 compute_normal(){
    switch(face_index){
        case 0: return vec3(1.0, fragUV.y * 2.0 - 1.0, fragUV.x * 2.0 - 1.0); // +X
        case 1: return vec3(-1.0, fragUV.y * 2.0 - 1.0, -(fragUV.x * 2.0 - 1.0)); // -X
        case 2: return vec3(fragUV.x * 2.0 - 1.0, 1.0, fragUV.y * 2.0 - 1.0); // +Y
        case 3: return vec3(fragUV.x * 2.0 - 1.0, -1.0, -(fragUV.y * 2.0 - 1.0)); // -Y
        case 4: return vec3(fragUV.x * 2.0 - 1.0, fragUV.y * 2.0 - 1.0, 1.0); // +Z
        case 5: return vec3(-(fragUV.x * 2.0 - 1.0), fragUV.y * 2.0 - 1.0, -1.0); // -Z
        default: return vec3(0.0);
    }
}

void main(){
    vec3 normal = normalize(compute_normal());

    fragColor = vec4(filter(normal), 1.0);
}