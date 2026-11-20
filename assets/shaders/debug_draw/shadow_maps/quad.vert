#version 400 core

uniform vec4 rect; //x0, y0, x1, y1 in NDC

out vec2 uv;

void main()
{
    vec2 corner = vec2(float(gl_VertexID & 1), float((gl_VertexID >> 1) & 1)); //strip order: (0,0) (1,0) (0,1) (1,1)
    uv = corner;
    gl_Position = vec4(mix(rect.xy, rect.zw, corner), 0.0, 1.0);
}