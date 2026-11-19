#include "vertex_layout.glsl"

const int MAX_BONES = 100;
const int MAX_BONE_INFLUENCE = 4;
uniform mat4 finalBonesMatrices[MAX_BONES];

const bool CALC_ALL = true;
const bool CALC_POS = false;

struct BoneMatricesRes{
    vec4 totalPosition;
    vec3 totalNormal;
};

BoneMatricesRes CalcBoneMatrices(bool calc_norm)
{
    BoneMatricesRes res;
    res.totalPosition = vec4(0.0f);
    res.totalNormal = vec3(0.0f);

    for(int i = 0; i < MAX_BONE_INFLUENCE ; i++)
    {
        if(boneIds[i] == -1) continue;

        if(boneIds[i] >= MAX_BONES) 
        {
            res.totalPosition = vec4(aPos, 1.0f);
            res.totalNormal = calc_norm ? aNormal : vec3(0.0f);
            break;
        }

        vec4 localPosition = finalBonesMatrices[boneIds[i]] * vec4(aPos, 1.0f);
        res.totalPosition += localPosition * weights[i];

	    if(calc_norm)
	    {
	        vec3 localNormal = mat3(finalBonesMatrices[boneIds[i]]) * aNormal;
            res.totalNormal += localNormal * weights[i];
	    }
    }
    return res;
}










