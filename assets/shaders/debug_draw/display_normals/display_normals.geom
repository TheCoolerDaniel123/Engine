#version 400 core

layout (triangles) in;
layout (line_strip, max_vertices = 18) out; //3 vertices x 3 vectors x 2 points

in VS_OUT {
    vec3 normal;
    vec3 tangent;
    vec3 bitangent;
} gs_in[];

uniform float magnitude;
uniform mat4 projection;
uniform int bitmask; //bit mask: 1 normals, 2 tangents, 4 bitangents

out vec3 lineColor;

void Line(vec4 origin, vec3 direction, vec3 color)
{
    lineColor = color;
    gl_Position = projection * origin;
    EmitVertex();
    gl_Position = projection * (origin + vec4(direction, 0.0) * magnitude);
    EmitVertex();
    EndPrimitive();
}

void main()
{
    for (int i = 0; i < 3; ++i)
    {
        vec4 origin = gl_in[i].gl_Position;
        if ((bitmask & 1) != 0) Line(origin, gs_in[i].normal,    vec3(0.0, 0.0, 1.0));
        if ((bitmask & 2) != 0) Line(origin, gs_in[i].tangent,   vec3(1.0, 0.0, 0.0));
        if ((bitmask & 4) != 0) Line(origin, gs_in[i].bitangent, vec3(0.0, 1.0, 0.0));
    }
}