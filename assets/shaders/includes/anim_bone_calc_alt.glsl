#include "vertex_layout.glsl"

//MAX_BONES is injected by the engine (kMaxBones in Skeleton.h)
const int MAX_BONE_INFLUENCE = 4; 
uniform mat4 finalBonesMatrices[MAX_BONES];

struct BoneMatricesRes
{
    vec4 totalPosition;
    vec3 totalNormal;
    vec3 totalTangent;
    vec3 totalBitangent;
};

BoneMatricesRes CalcBoneMatrices(bool calc_norm, bool calc_tangents)
{
    BoneMatricesRes res;
    res.totalPosition = vec4(0.0);
    res.totalNormal = vec3(0.0);
    res.totalTangent = vec3(0.0);
    res.totalBitangent = vec3(0.0);
    float totalWeight = 0.0;

    for (int i = 0; i < MAX_BONE_INFLUENCE; i++)
    {
        int id = boneIds[i];
        if (id < 0 || id >= MAX_BONES) continue;

        mat4 bone = finalBonesMatrices[id];
        float w = weights[i];
        totalWeight += w;

        res.totalPosition += bone * vec4(aPos, 1.0) * w;
        if (calc_norm) res.totalNormal += mat3(bone) * aNormal * w;
        if (calc_tangents)
        {
            res.totalTangent += mat3(bone) * aTangent * w;
            res.totalBitangent += mat3(bone) * aBitangent * w;
        }
    }

    if (totalWeight < 0.0001) //a rigid part of the model, or a vertex without influences: keep the bind pose
    {
        res.totalPosition = vec4(aPos, 1.0);
        res.totalNormal = calc_norm ? aNormal : vec3(0.0);
        res.totalTangent = calc_tangents ? aTangent : vec3(0.0);
        res.totalBitangent = calc_tangents ? aBitangent : vec3(0.0);
    }
    return res;
}
