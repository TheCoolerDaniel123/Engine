#ifndef SHADOW_UNIFORMS_INCLUDED
#define SHADOW_UNIFORMS_INCLUDED

uniform float p_far_plane;
uniform mat4 s_lightSpaceMatrices[MAX_SPOT_SHADOW_MAPS];

uniform sampler2D DirLight_depthMap;
uniform samplerCube PointLight_depthMaps[MAX_POINT_SHADOW_MAPS];
uniform sampler2D SpotLight_depthMaps[MAX_SPOT_SHADOW_MAPS];

#endif