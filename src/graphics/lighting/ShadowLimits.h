#pragma once

#include "graphics/shader/ShaderProgram.h" //ShaderDefines

struct ShadowLimits
{
	unsigned point = 0;
	unsigned spot = 0;
};

ShadowLimits QueryShadowLimits(); //needs a current GL context
ShaderDefines LightingDefines(const ShadowLimits& limits);