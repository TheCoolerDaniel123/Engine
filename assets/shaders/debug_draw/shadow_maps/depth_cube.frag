#version 400 core

in vec2 uv;
out vec4 FragColor;

uniform samplerCube depthMap;
uniform int face; //0..5 = +X -X +Y -Y +Z -Z

void main()
{
    vec2 c = uv * 2.0 - 1.0;
    vec3 dir;
    if      (face == 0) dir = vec3( 1.0, -c.y, -c.x);
    else if (face == 1) dir = vec3(-1.0, -c.y,  c.x);
    else if (face == 2) dir = vec3( c.x,  1.0,  c.y);
    else if (face == 3) dir = vec3( c.x, -1.0, -c.y);
    else if (face == 4) dir = vec3( c.x, -c.y,  1.0);
    else                dir = vec3(-c.x, -c.y, -1.0);
    FragColor = vec4(vec3(texture(depthMap, dir).r), 1.0);
}