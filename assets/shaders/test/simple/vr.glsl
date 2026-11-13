#version 400 core

layout(location = 0) in vec3 vertex_position;
layout(location = 2) in vec2 vertex_uv;
layout(location = 3) in vec3 vertex_color;

uniform mat4 view;
uniform mat4 projection;

out vec3 color;
out vec2 uv;

void main()
{
	color = vertex_color;
	uv = vertex_uv;
	gl_Position = projection * view * vec4(vertex_position, 1.0);
}