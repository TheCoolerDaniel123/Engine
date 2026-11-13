#include "light_structs.glsl"
#include "settings.glsl"
#include "material.glsl"

struct LightCalcRes{
    vec3 ambient;
    vec3 diffuse; 
    vec3 specular;
};

vec3 GetFinalLighting(LightCalcRes res) { return res.ambient + res.diffuse + res.specular; }

LightCalcRes ApplyShadow(LightCalcRes res, float shadow)
{
    res.diffuse *= 1.0 - shadow;
    res.specular *= 1.0 - shadow;
    return res;
}

LightCalcRes CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir, vec2 texCoords)
{
    vec3 lightDir = normalize(light.position - fragPos);

    //diffuse shading
    float diff = max(dot(normal, lightDir), 0.0);

    //specular shading
    vec3 halfwayDir = normalize(lightDir + viewDir);  
    float spec = pow(max(dot(normal, halfwayDir), 0.0), m_shininess);

    //attenuation
    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));  
  
    //combine results
    vec3 specular_color = vec3(texture(texture_specular1, texCoords));
    if(!has_spec)
        specular_color = m_specular;

    LightCalcRes result;
    result.ambient = light.ambient * vec3(texture(texture_diffuse1, texCoords));
    result.diffuse = light.diffuse * diff * vec3(texture(texture_diffuse1, texCoords));
    result.specular = light.specular * spec * specular_color;

    result.ambient *= attenuation;
    result.diffuse *= attenuation;
    result.specular *= attenuation;

    return result;
}

LightCalcRes CalcDirLight(DirLight light, vec3 normal, vec3 viewDir, vec2 texCoords)
{
    vec3 lightDir = normalize(-light.direction);

    //diffuse shading
    float diff = max(dot(normal, lightDir), 0.0); 

    //specular shading
    vec3 halfwayDir = normalize(lightDir + viewDir);  
    float spec = pow(max(dot(normal, halfwayDir), 0.0), m_shininess);

    //combine results
    vec3 specular_color = vec3(texture(texture_specular1, texCoords));
    if(!has_spec)
        specular_color = m_specular;

    LightCalcRes result;
    result.ambient = light.ambient * vec3(texture(texture_diffuse1, texCoords));
    result.diffuse = light.diffuse * diff * vec3(texture(texture_diffuse1, texCoords));
    result.specular = light.specular * spec * specular_color;

    return result;
}

LightCalcRes CalcSpotLight(SpotLight light, vec3 normal, vec3 fragPos, vec3 viewDir, vec2 texCoords)
{
    vec3 lightDir = normalize(light.position - fragPos);

    //diffuse shading
    float diff = max(dot(normal, lightDir), 0.0);

    //specular shading
    vec3 halfwayDir = normalize(lightDir + viewDir);  
    float spec = pow(max(dot(normal, halfwayDir), 0.0), m_shininess);

    //attenuation
    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance)); 
   
    //spotlight intensity
    float theta = dot(lightDir, normalize(-light.direction)); 
    float epsilon = light.cutOff - light.outerCutOff;
    float intensity = clamp((theta - light.outerCutOff) / epsilon, 0.0, 1.0);

    //combine results
    vec3 specular_color = vec3(texture(texture_specular1, texCoords));
    if(!has_spec)
        specular_color = m_specular;

    LightCalcRes result;    
    result.ambient = light.ambient * vec3(texture(texture_diffuse1, texCoords));
    result.diffuse = light.diffuse * diff * vec3(texture(texture_diffuse1, texCoords));
    result.specular = light.specular * spec * specular_color;

    result.ambient *= attenuation * intensity;
    result.diffuse *= attenuation * intensity;
    result.specular *= attenuation * intensity;
 
    return result;
}
