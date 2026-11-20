#version 400 core

out vec4 FragColor;

#include "includes/settings.glsl"

#include "includes/light_calc.glsl"
#include "includes/shadow_calc.glsl"

#include "includes/light_uniforms.glsl"
#include "includes/shadow_uniforms.glsl"

#include "includes/material.glsl"

uniform int debug_view; //0 = normal rendering, 1 = final normal as a color

in VS_OUT {
    vec3 FragPos;
    vec3 Normal;
    vec2 TexCoords;
    mat3 TBN;
    vec4 FragPosLightSpace;
} fs_in;

uniform int numPointLights;
uniform int numSpotLights;

void main()
{    
    if(!has_lighting)
    {
	    FragColor = texture(texture_diffuse1, fs_in.TexCoords);
	    return;
    }

    vec3 viewDir = normalize(viewPos - fs_in.FragPos);
    vec3 normal = normalize(fs_in.Normal);

    if(has_norm)
    {
        normal = texture(texture_normal1, fs_in.TexCoords).rgb;
        normal = normal * 2.0 - 1.0;
        normal = normalize(fs_in.TBN * normal);
    }

    if(debug_view == 1)
    {
        FragColor = vec4(normal * 0.5 + 0.5, 1.0);
        return;
    }

    vec3 lighting = vec3(0.0f); 

    LightCalcRes res = CalcDirLight(dirLight, normal, viewDir, fs_in.TexCoords);
    if(has_shadow)
        res = ApplyShadow(res, DirShadowCalc(fs_in.FragPosLightSpace, normal, normalize(-dirLight.direction), DirLight_depthMap));
    lighting += GetFinalLighting(res);
    
    for(int i = 0; i < numPointLights; i++)
    {
	    res = CalcPointLight(pointLights[i], normal, fs_in.FragPos, viewDir, fs_in.TexCoords);
	    if(has_shadow && i < MAX_POINT_SHADOW_MAPS)
	        res = ApplyShadow(res, OmnidirShadowCalc(fs_in.FragPos, pointLights[i].position, viewPos, p_far_plane, normalize(fs_in.Normal), PointLight_depthMaps[i]));
	    lighting += GetFinalLighting(res);
    }
        
    for(int i = 0; i < numSpotLights; i++)
    {
	    res = CalcSpotLight(spotLights[i], normal, fs_in.FragPos, viewDir, fs_in.TexCoords);
	    if(has_shadow && i < MAX_SPOT_SHADOW_MAPS)
	        res = ApplyShadow(res, DirShadowCalc(s_lightSpaceMatrices[i] * vec4(fs_in.FragPos, 1.0f), normal, normalize(spotLights[i].position - fs_in.FragPos), SpotLight_depthMaps[i]));
	    lighting += GetFinalLighting(res);
    }
        
    FragColor = vec4(lighting, 1.0);
}



