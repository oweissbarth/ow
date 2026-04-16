#version 450

// This shader is used to filter a cubemap.
// It will be used 6 times to filter each face of the cubemap.
// The rendered geometry is a simple quad that covers the entire screen, and the shader will sample the input cubemap using the view direction corresponding to each face of the cubemap.
// The result is the blurred cubemap

in vec2 fragUV;
out vec4 fragColor;

uniform int face_index;
uniform samplerCube input_cubemap;

#define PI 3.1415926538



vec3 compute_direction(int face_index){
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
    vec3 direction = normalize(compute_direction(face_index));

    vec3 irradiance = vec3(0.0);  

    vec3 up    = vec3(0.0, 1.0, 0.0);
    vec3 right = normalize(cross(up, direction));
    up         = normalize(cross(direction, right));

    float sampleDelta = 0.025;
    float nrSamples = 0.0; 
    for(float phi = 0.0; phi < 2.0 * PI; phi += sampleDelta)
    {
        for(float theta = 0.0; theta < 0.5 * PI; theta += sampleDelta)
        {
            // spherical to cartesian (in tangent space)
            vec3 tangentSample = vec3(sin(theta) * cos(phi),  sin(theta) * sin(phi), cos(theta));
            // tangent space to world
            vec3 sampleVec = tangentSample.x * right + tangentSample.y * up + tangentSample.z * direction; 

            irradiance += texture(input_cubemap, sampleVec).rgb * cos(theta) * sin(theta);
            nrSamples++;
        }
    }
    irradiance = PI * irradiance * (1.0 / float(nrSamples));
    fragColor = vec4(irradiance, 1.0);
}