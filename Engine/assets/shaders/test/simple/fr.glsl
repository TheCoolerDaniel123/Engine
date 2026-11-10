#version 400 core

in vec3 color;
in vec2 uv;
out vec4 frag_color;

uniform sampler2D tex;

void main()
{
	frag_color = texture(tex, uv) * vec4(color, 1.0);
}