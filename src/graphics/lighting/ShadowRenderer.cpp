#include "ShadowRenderer.h"

#include <array>
#include <cmath>
#include <format>

#include <glm/gtc/matrix_transform.hpp>

#include "graphics/TextureUnits.h"
#include "graphics/shader/ShaderNames.h"
#include "graphics/shader/ShaderProgram.h"

namespace
{
	namespace sn = ShaderNames;

	//Units that follow the material units: directional map, two placeholders, then the point and spot arrays.
	constexpr unsigned kDirUnit = kMaterialTextureUnits;
	constexpr unsigned kDummy2DUnit = kDirUnit + 1;
	constexpr unsigned kDummyCubeUnit = kDirUnit + 2;
	constexpr unsigned kArraysFirstUnit = kDirUnit + 3;
	static_assert(kArraysFirstUnit == kMaterialTextureUnits + kFixedShadowUnits, "keep in sync with TextureUnits.h");

	//Restores the GL state that a shadow pass changes.
	class StateGuard
	{
		public:
			StateGuard()
			{
				glGetIntegerv(GL_VIEWPORT, viewport);
				glGetIntegerv(GL_FRAMEBUFFER_BINDING, &framebuffer);
				culling = glIsEnabled(GL_CULL_FACE);
			}
			~StateGuard()
			{
				glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(framebuffer));
				glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
				if (culling) glEnable(GL_CULL_FACE);
			}
			StateGuard(const StateGuard&) = delete;
			StateGuard& operator=(const StateGuard&) = delete;

		private:
			GLint viewport[4]{};
			GLint framebuffer = 0;
			GLboolean culling = GL_FALSE;
	};

	//lookAt degenerates (NaN) when the view direction is parallel to the up vector.
	glm::mat4 LookAtSafe(const glm::vec3& eye, const glm::vec3& direction)
	{
		const glm::vec3 dir = glm::normalize(direction);
		const glm::vec3 up = std::abs(dir.y) > 0.99f ? glm::vec3(0.f, 0.f, 1.f) : glm::vec3(0.f, 1.f, 0.f);
		return glm::lookAt(eye, eye + dir, up);
	}

	std::array<glm::mat4, 6> CubeTransforms(const glm::vec3& pos, const glm::mat4& proj)
	{
		return std::array<glm::mat4, 6>{
			proj * glm::lookAt(pos, pos + glm::vec3(1.f, 0.f, 0.f), glm::vec3(0.f, -1.f, 0.f)),
			proj * glm::lookAt(pos, pos + glm::vec3(-1.f, 0.f, 0.f), glm::vec3(0.f, -1.f, 0.f)),
			proj * glm::lookAt(pos, pos + glm::vec3(0.f, 1.f, 0.f), glm::vec3(0.f, 0.f, 1.f)),
			proj * glm::lookAt(pos, pos + glm::vec3(0.f, -1.f, 0.f), glm::vec3(0.f, 0.f, -1.f)),
			proj * glm::lookAt(pos, pos + glm::vec3(0.f, 0.f, 1.f), glm::vec3(0.f, -1.f, 0.f)),
			proj * glm::lookAt(pos, pos + glm::vec3(0.f, 0.f, -1.f), glm::vec3(0.f, -1.f, 0.f)),
		};
	}
}

ShadowRenderer::ShadowRenderer(
	ShaderProgram& dirDepthShader,
	ShaderProgram& omniDepthShader,
	ShadowLimits shadowLimits,
	ShadowMapSizes mapSizes)
	:
	dirDepth(dirDepthShader),
	omniDepth(omniDepthShader),
	limits(shadowLimits),
	sizes(mapSizes),
	dirMap(DepthTarget::Kind::Planar, sizes.dir),
	dummy2D(DepthTarget::Kind::Planar, 1),
	dummyCube(DepthTarget::Kind::Cube, 1)
{
	spotFirstUnit = kArraysFirstUnit + limits.point;
	pointMaps.reserve(limits.point);
	spotMaps.reserve(limits.spot);

	//Uniform names are built once, not every frame.
	for (unsigned i = 0; i < limits.point; ++i)
		pointMapNames.push_back(std::format("{}[{}]", sn::Shadows::PointLightMapsArray, i));
	for (unsigned i = 0; i < limits.spot; ++i)
	{
		spotMapNames.push_back(std::format("{}[{}]", sn::Shadows::SpotLightMapsArray, i));
		spotMatrixNames.push_back(std::format("{}[{}]", sn::Matrices::SpotLightSpaceArray, i));
	}
	for (unsigned face = 0; face < 6; ++face)
		pointTransformNames.push_back(std::format("{}[{}]", sn::Matrices::PointLightSpaceArray, face));

	//Clearing gives depth 1.0, i.e. "nothing blocks the light": placeholders and an unused sun stay shadowless.
	const StateGuard guard;
	dirMap.BindForWrite();
	dummy2D.BindForWrite();
	dummyCube.BindForWrite();
}

void ShadowRenderer::Render(const LightSet& lights, const DrawCasters& drawCasters)
{
	const std::size_t pointCount = std::min<std::size_t>(lights.point.size(), limits.point);
	const std::size_t spotCount = std::min<std::size_t>(lights.spot.size(), limits.spot);

	//Maps follow the number of lights (extra lights beyond the limits just have no shadows).
	while (pointMaps.size() < pointCount) { pointMaps.emplace_back(DepthTarget::Kind::Cube, sizes.point); dirty = true; }
	while (pointMaps.size() > pointCount) { pointMaps.pop_back(); dirty = true; }
	while (spotMaps.size() < spotCount) { spotMaps.emplace_back(DepthTarget::Kind::Planar, sizes.spot); dirty = true; }
	while (spotMaps.size() > spotCount) { spotMaps.pop_back(); dirty = true; }

	if (!dirty && framesSinceUpdate + 1 < updateInterval)
	{
		++framesSinceUpdate;
		return;
	}
	framesSinceUpdate = 0;
	dirty = false;

	const StateGuard guard;
	glDisable(GL_CULL_FACE); //front faces are biased in the depth shaders, so both sides must be rasterized

	//Directional light
	if (lights.dir)
	{
		const DirParams& d = params.dir;
		const glm::vec3 dir = glm::normalize(lights.dir->direction);
		const glm::mat4 proj = glm::ortho(-d.halfSize, d.halfSize, -d.halfSize, d.halfSize, d.nearPlane, d.farPlane);
		dirMatrix = proj * LookAtSafe(d.center - dir * d.distance, dir);

		dirDepth.Use();
		dirDepth.Set(sn::Matrices::GeneralLightSpace, dirMatrix);
		dirDepth.Set(sn::Shadows::DepthBias, d.bias / (d.farPlane - d.nearPlane));
		dirMap.BindForWrite();
		drawCasters(dirDepth);
	}
	else dirMap.BindForWrite(); //clear a map that might still hold an old sun

	//Spot lights (same depth shader as the sun)
	spotMatrices.assign(spotCount, glm::mat4(1.f));
	if (spotCount > 0)
	{
		const SpotParams& s = params.spot;
		dirDepth.Use();
		dirDepth.Set(sn::Shadows::DepthBias, s.bias);

		for (std::size_t i = 0; i < spotCount; ++i)
		{
			const SpotLight& l = lights.spot[i];
			//the shadow frustum follows the cone: a bit wider than the outer cut-off angle
			const float fov = glm::clamp(2.f * std::acos(l.outerCutOff) * 1.1f, glm::radians(10.f), glm::radians(170.f));
			const glm::mat4 proj = glm::perspective(fov, 1.f, s.nearPlane, s.farPlane);
			spotMatrices[i] = proj * LookAtSafe(l.position, l.direction);

			dirDepth.Set(sn::Matrices::GeneralLightSpace, spotMatrices[i]);
			spotMaps[i].BindForWrite();
			drawCasters(dirDepth);
		}
	}

	//Point lights: one cube map each, six faces in one pass via the geometry shader
	if (pointCount > 0)
	{
		const PointParams& p = params.point;
		const glm::mat4 proj = glm::perspective(glm::radians(90.f), 1.f, p.nearPlane, p.farPlane);

		omniDepth.Use();
		omniDepth.Set(sn::Shadows::PointShadowProjFarPlane, p.farPlane);

		for (std::size_t i = 0; i < pointCount; ++i)
		{
			const glm::vec3& pos = lights.point[i].position;
			const auto transforms = CubeTransforms(pos, proj);
			for (std::size_t face = 0; face < 6; ++face)
				omniDepth.Set(pointTransformNames[face], transforms[face]);
			omniDepth.Set(sn::Shadows::LightCasterPos, pos);

			pointMaps[i].BindForWrite();
			drawCasters(omniDepth);
		}
	}
}

void ShadowRenderer::Bind(const ShaderProgram& shader) const
{
	shader.Set(sn::Settings::UseShadows, true);

	//Every sampler in the shader must point at a texture of its own type, otherwise the draw call
	//fails with GL_INVALID_OPERATION; unused array slots therefore use the 1x1 placeholders.
	dummy2D.BindTexture(kDummy2DUnit);
	dummyCube.BindTexture(kDummyCubeUnit);

	dirMap.BindTexture(kDirUnit);
	shader.Set(sn::Shadows::DirLightMap, static_cast<int>(kDirUnit));
	shader.Set(sn::Matrices::DirLightSpace, dirMatrix);

	for (unsigned i = 0; i < limits.point; ++i)
	{
		unsigned unit = kDummyCubeUnit;
		if (i < pointMaps.size())
		{
			unit = kArraysFirstUnit + i;
			pointMaps[i].BindTexture(unit);
		}
		shader.Set(pointMapNames[i], static_cast<int>(unit));
	}
	shader.Set(sn::Shadows::PointShadowProjFarPlane, params.point.farPlane);

	for (unsigned i = 0; i < limits.spot; ++i)
	{
		unsigned unit = kDummy2DUnit;
		if (i < spotMaps.size())
		{
			unit = spotFirstUnit + i;
			spotMaps[i].BindTexture(unit);
			shader.Set(spotMatrixNames[i], spotMatrices[i]);
		}
		shader.Set(spotMapNames[i], static_cast<int>(unit));
	}

	glActiveTexture(GL_TEXTURE0);
}