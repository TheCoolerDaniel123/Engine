#version 400 core

#include "includes/settings.glsl"
#include "includes/vertex_layout.glsl"
#include "includes/anim_bone_calc.glsl"

uniform mat4 model;

void main()
{
    vec4 pos = vec4(aPos, 1.0f);
     
    if(has_skin)
    {
	    BoneMatricesRes res = CalcBoneMatrices(false, false);
	    pos = res.totalPosition;
    }

    gl_Position = model * pos;
}
