#version 400 core

#include "includes/settings.glsl"
#include "includes/vertex_layout.glsl"
#include "includes/anim_bone_calc_alt.glsl"
#include "includes/tbn_calc.glsl"

uniform mat4 projection;
uniform mat4 view;
uniform mat4 model;
uniform mat3 normalMatrix; //transpose(inverse(mat3(model))), computed on the CPU once per object
uniform mat4 d_lightSpaceMatrix;

out VS_OUT {
    vec3 FragPos;
    vec3 Normal;
    vec2 TexCoords;
    mat3 TBN;
    vec4 FragPosLightSpace;
} vs_out;

void main()
{
    vec4 pos = vec4(aPos, 1.0);
    vec3 norm = aNormal;
    vec3 tangent = aTangent;
    vec3 bitangent = aBitangent;

    if (has_anim)
    {
        BoneMatricesRes res = CalcBoneMatrices(has_lighting, has_lighting && has_norm);
        pos = res.totalPosition;
        norm = res.totalNormal;
        tangent = res.totalTangent;
        bitangent = res.totalBitangent;
    }

    vs_out.TexCoords = aTexCoords;

    if (has_lighting)
    {
        vs_out.FragPos = vec3(model * pos);
        vs_out.Normal = normalize(normalMatrix * norm);

        if (has_norm)
            vs_out.TBN = CalcTBN(vs_out.Normal, tangent, bitangent, mat3(model));
    }

    if (has_shadow)
        vs_out.FragPosLightSpace = d_lightSpaceMatrix * model * pos;

    gl_Position = projection * view * model * pos;
}