#version 400 core

in vec3 normal;
in vec2 uv;
out vec4 frag_color;

uniform sampler2D texture_diffuse1;

void main()
{
	float light = 0.3 + 0.7 * max(dot(normalize(normal), normalize(vec3(0.4, 1.0, 0.6))), 0.0);
	frag_color = vec4(texture(texture_diffuse1, uv).rgb * light, 1.0);
}