#version 400 core

layout(location = 0) in vec3 vertex_position;
layout(location = 1) in vec3 vertex_normal;
layout(location = 2) in vec2 vertex_uv;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

out vec3 normal;
out vec2 uv;

void main()
{
	normal = mat3(transpose(inverse(model))) * vertex_normal;
	uv = vertex_uv;
	gl_Position = projection * view * model * vec4(vertex_position, 1.0);
}