#version 400 core

#include "includes/light_calc.glsl"
#include "includes/light_uniforms.glsl"

uniform int numPointLights;
uniform int numSpotLights;

in vec3 normal;
in vec3 fragPos;
in vec2 uv;
out vec4 frag_color;

void main()
{
	vec3 n = normalize(normal);
	vec3 viewDir = normalize(viewPos - fragPos);

	vec3 color = GetFinalLighting(CalcDirLight(dirLight, n, viewDir, uv));
	for (int i = 0; i < numPointLights; ++i)
		color += GetFinalLighting(CalcPointLight(pointLights[i], n, fragPos, viewDir, uv));
	for (int i = 0; i < numSpotLights; ++i)
		color += GetFinalLighting(CalcSpotLight(spotLights[i], n, fragPos, viewDir, uv));

	frag_color = vec4(color, 1.0);
}