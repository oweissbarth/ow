#version 450

in vec2 fragTex;
out vec4 fragColor;

uniform sampler2D tex;

layout(std140, binding = 0) uniform FrameData {
    mat4 viewMatrix;
    mat4 projectionMatrix;

    vec4 cameraPosition; // padded
    vec4 params; // exposure, unused, unused, unused
};

vec3 ACESFilmic(vec3 x)
{
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

void main()
{
    float exposure = params.x;

    
    vec3 radiance = texture(tex, fragTex).rgb;
    radiance *= pow(2.0, exposure);

    /* Tone mapping */
    vec3 color = ACESFilmic(radiance);

    /* Gamma correction */
    color = pow(color, vec3(1.0/2.2));  

    fragColor = vec4(color, 1.0);
}