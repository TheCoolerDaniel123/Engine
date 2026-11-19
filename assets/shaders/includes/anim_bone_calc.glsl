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
    
    return res;
}










