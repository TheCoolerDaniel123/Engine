#include "ShadowLimits.h"

#include <algorithm>
#include <format>

#include <GL/glew.h>

#include "core/Log.h"
#include "graphics/Light.h"
#include "graphics/TextureUnits.h"

ShadowLimits QueryShadowLimits()
{
	GLint units = 0;
	glGetIntegerv(GL_MAX_TEXTURE_IMAGE_UNITS, &units);

	const int reserved = static_cast<int>(kMaterialTextureUnits + kFixedShadowUnits);
	const unsigned available = static_cast<unsigned>(std::max(0, units - reserved));

	ShadowLimits limits;
	limits.point = std::min<unsigned>(available / 2, static_cast<unsigned>(kMaxPointLights));
	limits.spot = std::min<unsigned>(available - available / 2, static_cast<unsigned>(kMaxSpotLights));

	Log::Message(std::format("Texture units: {}; shadow maps: {} point, {} spot", units, limits.point, limits.spot), Log::LOG_INIT);
	return limits;
}

ShaderDefines LightingDefines(const ShadowLimits& limits)
{
	//GLSL arrays can't have zero size, so at least 1
	return {
		{ "MAX_POINT_LIGHTS",       std::to_string(kMaxPointLights) },
		{ "MAX_SPOT_LIGHTS",        std::to_string(kMaxSpotLights) },
		{ "MAX_POINT_SHADOW_MAPS",  std::to_string(std::max(1u, limits.point)) },
		{ "MAX_SPOT_SHADOW_MAPS",   std::to_string(std::max(1u, limits.spot)) },
	};
}