#version 450
layout(location = 0) in vec3 i_pos;
layout(location = 1) in vec3 i_norm;
layout(location = 2) in vec2 i_tex;

out vec2 fragUV;

void main()
{
  fragUV = i_tex;
  //gl_Position =  vec4(i_tex * 2.0 - 1.0, 0.0, 1.0);
  gl_Position =  vec4(i_pos, 1.0);
}