#version 400 core

in vec2 uv;
out vec4 FragColor;

uniform sampler2D depthMap;
uniform bool perspective;
uniform float nearPlane;
uniform float farPlane;

void main()
{
    float depth = texture(depthMap, uv).r;
    if (perspective)
    {
        float z = depth * 2.0 - 1.0; //back to NDC
        depth = (2.0 * nearPlane * farPlane) / (farPlane + nearPlane - z * (farPlane - nearPlane)) / farPlane;
    }
    FragColor = vec4(vec3(depth), 1.0);
}