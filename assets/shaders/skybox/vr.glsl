#version 400 core

layout(location = 0) in vec3 vertex_position;

uniform mat4 view;
uniform mat4 projection;

out vec3 direction;

void main()
{
	direction = vertex_position;
	vec4 pos = projection * view * vec4(vertex_position, 1.0);
	gl_Position = pos.xyww;   //z/w == 1.0: the sky is always behind everything
}