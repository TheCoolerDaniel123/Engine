#version 400 core

#include "includes/vertex_layout.glsl"
#include "includes/settings.glsl"
#include "includes/anim_bone_calc.glsl"

uniform mat4 lightSpaceMatrix;
uniform mat4 model;

void main()
{
    vec4 pos = vec4(aPos, 1.0f);
     
    if(has_anim)
    {
	    BoneMatricesRes res = CalcBoneMatrices(CALC_POS);
	    pos = res.totalPosition;
    }

    gl_Position = lightSpaceMatrix * model * pos;
}