#pragma once

#include <algorithm>
#include <functional>
#include <string>
#include <vector>

#include <glm/glm.hpp>

#include "graphics/lighting/DepthTarget.h"
#include "graphics/lighting/Light.h"
#include "graphics/lighting/ShadowLimits.h"

class ShaderProgram;

struct ShadowMapSizes
{
	int dir = 2048;
	int spot = 1024;
	int point = 512; //a cube map costs six flat ones
};

class ShadowRenderer
{
	public:
		struct DirParams
		{
			glm::vec3 center{ 0.f }; //middle of the shadowed area; move it with the player if needed
			float halfSize = 10.f; //half of the area's width and height
			float distance = 10.f; //from the center back towards the light
			float nearPlane = 0.1f;
			float farPlane = 30.f;
			float bias = 0.3f; //world units, normalized for the depth shader
		};
		struct PointParams { float nearPlane = 1.f; float farPlane = 25.f; };
		struct SpotParams { float nearPlane = 1.f; float farPlane = 25.f; float bias = 0.05f; }; //bias in depth units
		struct Params { DirParams dir; PointParams point; SpotParams spot; };

		//Draw every shadow caster with the given depth shader: set `model` and, for skinned meshes,
		//`has_skin` and the bone matrices. No materials are needed.
		using DrawCasters = std::function<void(const ShaderProgram& depthShader)>;

		ShadowRenderer(
			ShaderProgram& dirDepthShader,
			ShaderProgram& omniDepthShader,
			ShadowLimits shadowLimits,
			ShadowMapSizes mapSizes = {});

		Params params;

		void SetUpdateInterval(unsigned frames) { updateInterval = std::max(1u, frames); }
		void Invalidate() { dirty = true; }

		//Before the main pass. Skipped frames keep the previous maps.
		void Render(const LightSet& lights, const DrawCasters& drawCasters);

		//The shader must be in use. Sets every shadow sampler (unused slots get placeholders).
		void Bind(const ShaderProgram& shader) const;

		//for debug draw purposes
		const glm::mat4& DirLightSpace() const { return dirMatrix; }
		const std::vector<glm::mat4>& SpotLightSpaces() const { return spotMatrices; }
		const DepthTarget& DirMap() const { return dirMap; }
		const std::vector<DepthTarget>& SpotMaps() const { return spotMaps; }
		const std::vector<DepthTarget>& PointMaps() const { return pointMaps; }

	private:
		ShaderProgram& dirDepth;
		ShaderProgram& omniDepth;
		ShadowLimits limits;
		ShadowMapSizes sizes;

		DepthTarget dirMap;
		DepthTarget dummy2D;
		DepthTarget dummyCube;
		std::vector<DepthTarget> pointMaps;
		std::vector<DepthTarget> spotMaps;

		glm::mat4 dirMatrix{ 1.f };
		std::vector<glm::mat4> spotMatrices;

		std::vector<std::string> pointMapNames, spotMapNames, spotMatrixNames, pointTransformNames;
		unsigned spotFirstUnit = 0;

		unsigned updateInterval = 1;
		unsigned framesSinceUpdate = 0;
		bool dirty = true;
};