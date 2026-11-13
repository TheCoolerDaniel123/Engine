#pragma once

//Texture unit budget. Material textures occupy units 0 .. kMaterialTextureUnits - 1 in the order they were added.
inline constexpr unsigned kMaxTexturesPerRole = 2; //keep in sync with the sampler declarations in material.glsl
inline constexpr unsigned kTextureRoleCount = 4; //diffuse, specular, normal, height (see TextureRole)
inline constexpr unsigned kMaterialTextureUnits = kMaxTexturesPerRole * kTextureRoleCount; //8

//Shadows: directional map + a placeholder for sampler2D slots + a placeholder for samplerCube slots,
//then the point and spot arrays.
inline constexpr unsigned kFixedShadowUnits = 3;