
#version 450
layout(location = 0) in vec3 i_pos;
layout(location = 1) in vec3 i_norm;

layout(std140, binding = 0) uniform FrameData {
    mat4 viewMatrix;
    mat4 projectionMatrix;

    vec4 cameraPosition; // padded
};

layout(std140, binding = 1) uniform ObjectData {
    mat4 modelMatrix;
    mat4 modelViewProjectionMatrix;
    mat4 normalMatrix;
};

out vec3 fragPosition;
out vec3 fragNormal;

void main()
{
  fragNormal = (normalMatrix * vec4(i_norm, 0.0)).xyz;

  vec4 worldPosition = modelMatrix * vec4(i_pos, 1.0);
  fragPosition = vec3(worldPosition);
  gl_Position = modelViewProjectionMatrix * vec4(i_pos, 1.0);
}