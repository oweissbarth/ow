#version 450
layout(location = 0) in vec2 i_uv;

out vec2 fragUV;

void main()
{
  fragUV = i_uv;
  gl_Position =  vec4(0.0, 0.0, 0.0, 1.0);
}