#version 400 core

#include "includes/vertex_layout.glsl"

uniform mat4 view;
uniform mat4 projection;

out vec3 color;

void main()
{
    color = aColor;
    gl_Position = projection * view * vec4(aPos, 1.0);
}