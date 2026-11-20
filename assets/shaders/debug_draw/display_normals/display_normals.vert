#version 400 core

#include "includes/settings.glsl"
#include "includes/vertex_layout.glsl"
#include "includes/anim_bone_calc_alt.glsl"
#include "includes/tbn_calc.glsl"

uniform mat4 view;
uniform mat4 model;
uniform mat3 normalMatrix;

out VS_OUT {
    vec3 normal;
    vec3 tangent;
    vec3 bitangent;
} vs_out;

void main()
{
    vec4 pos = vec4(aPos, 1.0);
    vec3 norm = aNormal;
    vec3 tangent = aTangent;
    vec3 bitangent = aBitangent;

    if (has_anim)
    {
        BoneMatricesRes res = CalcBoneMatrices(true, true);
        pos = res.totalPosition;
        norm = res.totalNormal;
        tangent = res.totalTangent;
        bitangent = res.totalBitangent;
    }

    mat3 TBN = CalcTBN(normalize(normalMatrix * norm), tangent, bitangent, mat3(model));

    //all three vectors go to view space (the geometry shader works there), the same way for every vector
    mat3 viewRotation = mat3(view);
    vs_out.tangent = viewRotation * TBN[0];
    vs_out.bitangent = viewRotation * TBN[1];
    vs_out.normal = viewRotation * TBN[2];

    gl_Position = view * model * pos;
}