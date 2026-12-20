#version 450

// This shader is used to filter a cubemap.
// It will be used 6 times to filter each face of the cubemap.
// The rendered geometry is a simple quad that covers the entire screen, and the shader will sample the input cubemap using the view direction corresponding to each face of the cubemap.
// The filter function is a user provided function that takes the normal the filtered color.

in vec2 fragUV;
out vec4 fragColor;

uniform int face_index;
uniform sampler2D equirectangular_map;

#define PI 3.1415926538

vec2 to_equirectangular(vec3 dir){
    float phi = atan(dir.z, dir.x);
    float theta = asin(dir.y);
    // Image row 0 is the top of the image (stbi_loadf) and is uploaded at v=0,
    // so up (+Y) must map to v=0.
    return vec2((phi + PI) / (2.0 * PI), 1.0 - (theta + PI / 2.0) / PI);
}


vec3 compute_normal(int face_index){
    vec2 st = fragUV * 2.0 - 1.0; // [-1,1]
    switch(face_index){
        case 0: return vec3( 1.0, -st.y, -st.x); // +X
        case 1: return vec3(-1.0, -st.y,  st.x); // -X
        case 2: return vec3( st.x,  1.0,  st.y); // +Y
        case 3: return vec3( st.x, -1.0, -st.y); // -Y
        case 4: return vec3( st.x, -st.y, 1.0);  // +Z
        case 5: return vec3(-st.x, -st.y, -1.0); // -Z
        default:return vec3(0.0);
    }
}

void main(){
    vec3 normal = normalize(compute_normal(face_index));

    vec2 uv = to_equirectangular(normal);
    fragColor = vec4(texture(equirectangular_map, uv).rgb, 1.0);
}