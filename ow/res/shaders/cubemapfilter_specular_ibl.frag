#version 450

// This shader is used to filter a cubemap.
// It will be used 6 times to filter each face of the cubemap.
// The rendered geometry is a simple quad that covers the entire screen, and the shader will sample the input cubemap using the view direction corresponding to each face of the cubemap.
// The result is the blurred cubemap

in vec2 fragUV;
out vec4 fragColor;

uniform int face_index;
uniform samplerCube input_cubemap;
uniform float roughness = 0.5;

#define PI 3.1415926538

vec3 compute_direction(int face_index, vec2 fragUV){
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

float RadicalInverse_VdC(uint bits) 
{
    bits = (bits << 16u) | (bits >> 16u);
    bits = ((bits & 0x55555555u) << 1u) | ((bits & 0xAAAAAAAAu) >> 1u);
    bits = ((bits & 0x33333333u) << 2u) | ((bits & 0xCCCCCCCCu) >> 2u);
    bits = ((bits & 0x0F0F0F0Fu) << 4u) | ((bits & 0xF0F0F0F0u) >> 4u);
    bits = ((bits & 0x00FF00FFu) << 8u) | ((bits & 0xFF00FF00u) >> 8u);
    return float(bits) * 2.3283064365386963e-10; // / 0x100000000
}

vec2 Hammersley(uint i, uint N){
    return vec2(float(i)/float(N), RadicalInverse_VdC(i));
}

float GeometrySchlickGGX(float NoV, float roughness){
    float a = roughness;
    float k = (a * a) / 2.0;
    return NoV / (NoV * (1.0 - k) + k);
}

float GeometrySmith(float NoV, float NoL, float roughness){
    float ggx1 = GeometrySchlickGGX(NoV, roughness);
    float ggx2 = GeometrySchlickGGX(NoL, roughness);
    return ggx1 * ggx2;
}


vec3 ImportanceSampleGGX(vec2 Xi, float roughness, vec3 N){
    float a = roughness * roughness;
    
    float phi = 2.0 * PI * Xi.x;
    float cosTheta = sqrt((1.0 - Xi.y) / (1.0 + (a * a - 1.0) * Xi.y));
    float sinTheta = sqrt(1 - cosTheta * cosTheta);

    vec3 H = vec3(sinTheta * cos(phi), sinTheta * sin(phi), cosTheta);
    
    vec3 up = abs(N.z) < 0.999 ? vec3(0.0, 0.0, 1.0) : vec3(1.0, 0.0, 0.0);
    vec3 tangetX = normalize(cross(up, N));
    vec3 tangetY = cross(N, tangetX);

    // Tangent to world space
    return tangetX * H.x + tangetY * H.y + N * H.z;
}

void main(){
    vec3 direction = normalize(compute_direction(face_index, fragUV));

    vec3 N = direction;
    vec3 V = N; // view direction is the same as normal for environment map sampling

    vec3 prefilteredColor = vec3(0.0);  
    float totalWeight = 0.0;
    const int SAMPLE_COUNT = 1024;
    for(int i = 0; i < SAMPLE_COUNT; ++i){
        vec2 Xi = Hammersley(i, SAMPLE_COUNT);
        vec3 H = ImportanceSampleGGX(Xi, roughness, N);
        vec3 L = normalize(2.0 * dot(V, H) * H - V);

        float NoL = max(dot(N, L), 0.0);
        if(NoL > 0.0){
            prefilteredColor += texture(input_cubemap, L).rgb * NoL;
            totalWeight += NoL;
        }
    }
    prefilteredColor = prefilteredColor / totalWeight;
    fragColor = vec4(prefilteredColor, 1.0);
}