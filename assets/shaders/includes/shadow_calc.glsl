//array of offset direction for dir light sampling
vec3 gridSamplingDisk[20] = vec3[]
(
   vec3(1, 1,  1), vec3( 1, -1,  1), vec3(-1, -1,  1), vec3(-1, 1,  1), 
   vec3(1, 1, -1), vec3( 1, -1, -1), vec3(-1, -1, -1), vec3(-1, 1, -1),
   vec3(1, 1,  0), vec3( 1, -1,  0), vec3(-1, -1,  0), vec3(-1, 1,  0),
   vec3(1, 0,  1), vec3(-1,  0,  1), vec3( 1,  0, -1), vec3(-1, 0, -1),
   vec3(0, 1,  1), vec3( 0, -1,  1), vec3( 0, -1, -1), vec3( 0, 1, -1)
);

float LinearizeDepth(float depth, float near_plane, float far_plane)
{
    float z = depth * 2.0 - 1.0; //to NDC 
    return (2.0 * near_plane * far_plane) / (far_plane + near_plane - z * (far_plane - near_plane));
}

float DirShadowCalc(vec4 fragPosLightSpace, vec3 normal, vec3 lightDir, sampler2D depthMap)
{
    //perform perspective divide
    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;

    //transform to [0,1] range
    projCoords = projCoords * 0.5 + 0.5;

    //get closest depth value from light's perspective (using [0,1] range fragPosLight as coords)
    float closestDepth = texture(depthMap, projCoords.xy).r; 

    //get depth of current fragment from light's perspective
    float currentDepth = projCoords.z;

    //calculate bias (based on depth map resolution and slope)
    float bias = max(0.05 * (1.0 - dot(normal, lightDir)), 0.005);

    //PCF
    float shadow = 0.0;
    vec2 texelSize = 1.0 / textureSize(depthMap, 0);
    for(int x = -1; x <= 1; x++)
    {
        for(int y = -1; y <= 1; y++)
        {
            float pcfDepth = texture(depthMap, projCoords.xy + vec2(x, y) * texelSize).r; 
            //shadow += currentDepth - bias > pcfDepth  ? 1.0 : 0.0; //bias is added in the fragment shader
            shadow += currentDepth > pcfDepth ? 1.0 : 0.0;
        }    
    }
    shadow /= 9.0;
    
    //keep the shadow at 0.0 when outside the far_plane region of the light's frustum.
    if(projCoords.z > 1.0)
        shadow = 0.0;
        
    return shadow;
}

float OmnidirShadowCalc(vec3 fragPos, vec3 lightPos, vec3 viewPos, float far_plane, vec3 normal, samplerCube depthMap)
{
    //get vector between fragment position and light position
    vec3 fragToLight = fragPos - lightPos;
    
    //now get current linear depth as the length between the fragment and light position
    float currentDepth = length(fragToLight);
    float closestDepth;    

    float shadow = 0.0;
    int samples = 20;
    float viewDistance = length(viewPos - fragPos);
    float diskRadius = (1.0 + (viewDistance / far_plane)) / 25.0;

    //the depth difference between samples grows with tan(angle between the normal and the light):
    //grazing rays turn a small angular offset into a long way along the surface
    float cosTheta = max(dot(normal, normalize(lightPos - fragPos)), 0.1);
    float tanTheta = sqrt(1.0 - cosTheta * cosTheta) / cosTheta;
    float bias = max(0.05, diskRadius * 1.7 * tanTheta); //1.7 = length of the longest disk offset

    for(int i = 0; i < samples; i++)
    {
        closestDepth = texture(depthMap, fragToLight + gridSamplingDisk[i] * diskRadius).r;
        closestDepth *= far_plane;
        if(currentDepth - bias > closestDepth)
            shadow += 1.0;
    }
    shadow /= float(samples);
        
    //display closestDepth as debug (to visualize depth cubemap)
    //FragColor = vec4(vec3(closestDepth / p_far_plane), 1.0); 

    return shadow;
}


