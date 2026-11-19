#version 400 core

uniform float depth_bias; //light-space depth units, set by ShadowRenderer

void main()
{
    gl_FragDepth = gl_FragCoord.z + (gl_FrontFacing ? depth_bias : 0.0);
}