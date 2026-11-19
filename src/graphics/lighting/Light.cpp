#include "Light.h"

#include <algorithm>
#include <array>
#include <format>
#include <string>

#include "graphics/shader/ShaderNames.h"
#include "graphics/shader/ShaderProgram.h"

namespace
{
	namespace names = ShaderNames::Lighting;

	struct DirNames { std::string direction, ambient, diffuse, specular; };
	struct PointNames { std::string position, ambient, diffuse, specular, constant, linear, quadratic; };
	struct SpotNames
	{
		std::string position, direction, ambient, diffuse, specular, constant, linear, quadratic, cutOff, outerCutOff;
	};

	//Uniform names are built once; formatting them every frame - inefficient
	const DirNames& DirTable()
	{
		static const DirNames table = []
			{
				const auto f = [](std::string_view field) { return std::format("{}.{}", names::Uniforms::DirLight, field); };
				return DirNames{
					f(names::Properties::Direction),
					f(names::Properties::Ambient),
					f(names::Properties::Diffuse),
					f(names::Properties::Specular) };
			}();
		return table;
	}

	const std::array<PointNames, kMaxPointLights>& PointTable()
	{
		static const auto table = []
			{
				std::array<PointNames, kMaxPointLights> t;
				for (std::size_t i = 0; i < t.size(); ++i)
				{
					const auto f = [i](std::string_view field)
						{
							return std::format("{}[{}].{}", names::Uniforms::PointLights, i, field);
						};
					t[i] = PointNames{
						f(names::Properties::Position), f(names::Properties::Ambient), f(names::Properties::Diffuse),
						f(names::Properties::Specular), f(names::Properties::Constant), f(names::Properties::Linear),
						f(names::Properties::Quadratic) };
				}
				return t;
			}();
		return table;
	}

	const std::array<SpotNames, kMaxSpotLights>& SpotTable()
	{
		static const auto table = []
			{
				std::array<SpotNames, kMaxSpotLights> t;
				for (std::size_t i = 0; i < t.size(); ++i)
				{
					const auto f = [i](std::string_view field)
						{
							return std::format("{}[{}].{}", names::Uniforms::SpotLights, i, field);
						};
					t[i] = SpotNames{
						f(names::Properties::Position), f(names::Properties::Direction), f(names::Properties::Ambient),
						f(names::Properties::Diffuse), f(names::Properties::Specular), f(names::Properties::Constant),
						f(names::Properties::Linear), f(names::Properties::Quadratic), f(names::Properties::CutOff),
						f(names::Properties::OuterCutOff) };
				}
				return t;
			}();
		return table;
	}
}

void SpotLight::SetCone(float innerDegrees, float outerDegrees)
{
	cutOff = glm::cos(glm::radians(innerDegrees));
	outerCutOff = glm::cos(glm::radians(outerDegrees));
}

void LightSet::Upload(const ShaderProgram& shader, LightKind::Mask kinds) const
{
	if (kinds & LightKind::Dir)
	{
		const DirLight neutral{ .ambient = glm::vec3(0.f), .diffuse = glm::vec3(0.f), .specular = glm::vec3(0.f) };
		const DirLight& d = dir ? *dir : neutral; //no sun: zero colors, no NaN from a zero direction

		const DirNames& n = DirTable();
		shader.Set(n.direction, d.direction);
		shader.Set(n.ambient, d.ambient);
		shader.Set(n.diffuse, d.diffuse);
		shader.Set(n.specular, d.specular);
	}

	int pointCount = 0;
	if (kinds & LightKind::Point)
	{
		pointCount = static_cast<int>(std::min(point.size(), kMaxPointLights));
		const auto& table = PointTable();
		for (int i = 0; i < pointCount; ++i)
		{
			const PointLight& l = point[i];
			const PointNames& n = table[i];
			shader.Set(n.position, l.position);
			shader.Set(n.ambient, l.ambient);
			shader.Set(n.diffuse, l.diffuse);
			shader.Set(n.specular, l.specular);
			shader.Set(n.constant, l.constant);
			shader.Set(n.linear, l.linear);
			shader.Set(n.quadratic, l.quadratic);
		}
	}

	int spotCount = 0;
	if (kinds & LightKind::Spot)
	{
		spotCount = static_cast<int>(std::min(spot.size(), kMaxSpotLights));
		const auto& table = SpotTable();
		for (int i = 0; i < spotCount; ++i)
		{
			const SpotLight& l = spot[i];
			const SpotNames& n = table[i];
			shader.Set(n.position, l.position);
			shader.Set(n.direction, l.direction);
			shader.Set(n.ambient, l.ambient);
			shader.Set(n.diffuse, l.diffuse);
			shader.Set(n.specular, l.specular);
			shader.Set(n.constant, l.constant);
			shader.Set(n.linear, l.linear);
			shader.Set(n.quadratic, l.quadratic);
			shader.Set(n.cutOff, l.cutOff);
			shader.Set(n.outerCutOff, l.outerCutOff);
		}
	}

	shader.Set(names::Uniforms::PointLightCount, pointCount);
	shader.Set(names::Uniforms::SpotLightCount, spotCount);
}