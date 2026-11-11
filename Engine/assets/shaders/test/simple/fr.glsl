#version 400 core

in vec3 color;
in vec2 uv;
out vec4 frag_color;

uniform sampler2D texture_diffuse1;

void main()
{
	frag_color = texture(texture_diffuse1, uv) * vec4(color, 1.0);
}