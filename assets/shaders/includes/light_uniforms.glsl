#ifndef LIGHT_UNIFORMS_INCLUDED
#define LIGHT_UNIFORMS_INCLUDED

uniform vec3 viewPos;

uniform DirLight dirLight;
uniform PointLight pointLights[MAX_POINT_LIGHTS];
uniform SpotLight spotLights[MAX_SPOT_LIGHTS];

#endif









