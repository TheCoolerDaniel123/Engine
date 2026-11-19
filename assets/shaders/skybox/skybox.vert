#version 400 core

#include "includes/vertex_layout.glsl"

uniform mat4 view;
uniform mat4 projection;

out vec3 direction;

void main()
{
	direction = aPos;
	vec4 pos = projection * view * vec4(aPos, 1.0);
	gl_Position = pos.xyww;   //z/w == 1.0: the sky is always behind everything
}