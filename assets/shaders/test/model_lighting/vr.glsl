#version 400 core

#include "includes/vertex_layout.glsl"

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

out vec3 normal;
out vec3 fragPos;
out vec2 uv;

void main()
{
	vec4 world = model * vec4(aPos, 1.0);
	fragPos = world.xyz;
	normal = mat3(transpose(inverse(model))) * aNormal;
	uv = aTexCoords;
	gl_Position = projection * view * world;
}