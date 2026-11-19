#version 400 core

in vec4 FragPos;

uniform vec3 lightPos;
uniform float p_far_plane;

void main()
{
    float lightDistance = length(FragPos.xyz - lightPos);
    
    //map to [0;1] range by dividing by far_plane
    lightDistance = lightDistance / p_far_plane;
    
    gl_FragDepth = lightDistance;
}