#version 400 core

#include "includes/settings.glsl"
#include "includes/vertex_layout.glsl"
#include "includes/anim_bone_calc.glsl"


uniform mat4 projection;
uniform mat4 view;
uniform mat4 model;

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
    vec3 norm = aNormal;
    vec4 pos = vec4(aPos, 1.0f);

    if(has_skin)
    {
	    bool calc_norm = has_lighting ? CALC_ALL : CALC_POS;
	    BoneMatricesRes res = CalcBoneMatrices(calc_norm);
        norm = res.totalNormal;
        pos = res.totalPosition;
    }
    
    vs_out.TexCoords = aTexCoords;

    if(has_lighting)
    {
	    vs_out.FragPos = vec3(model * pos);
        vs_out.Normal = mat3(transpose(inverse(model))) * norm;
    }
    
    if(has_norm)
    {
	    vec3 T = normalize(vec3(model * vec4(aTangent, 0.0f)));
    	vec3 B = normalize(vec3(model * vec4(aBitangent, 0.0f)));
    	vec3 N = normalize(vec3(model * vec4(norm, 0.0f)));
    	vs_out.TBN = mat3(T, B, N);
    } 
    
    if(has_shadow)
	    vs_out.FragPosLightSpace = d_lightSpaceMatrix * model * pos;

    gl_Position = projection * view * model * pos;
}  