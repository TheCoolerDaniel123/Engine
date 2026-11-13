#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include <glm/glm.hpp>

class ShaderProgram;

//The same numbers go into GLSL as #define (see LightingDefines).
inline constexpr std::size_t kMaxPointLights = 10;
inline constexpr std::size_t kMaxSpotLights = 10;

struct DirLight
{
	glm::vec3 direction{ 0.f, -1.f, 0.f };
	glm::vec3 ambient{ 0.1f };
	glm::vec3 diffuse{ 0.8f };
	glm::vec3 specular{ 0.5f };
};

struct PointLight
{
	glm::vec3 position{ 0.f };
	glm::vec3 ambient{ 0.05f };
	glm::vec3 diffuse{ 0.8f };
	glm::vec3 specular{ 1.f };
	float constant = 1.f;
	float linear = 0.09f;
	float quadratic = 0.032f;
};

struct SpotLight
{
	glm::vec3 position{ 0.f };
	glm::vec3 direction{ 0.f, -1.f, 0.f };
	glm::vec3 ambient{ 0.f };
	glm::vec3 diffuse{ 1.f };
	glm::vec3 specular{ 1.f };
	float constant = 1.f;
	float linear = 0.09f;
	float quadratic = 0.032f;
	float cutOff = 0.9763f; //cosines: the shader compares them with dot()
	float outerCutOff = 0.9537f;

	void SetCone(float innerDegrees, float outerDegrees); //computes the cosines
};

namespace LightKind
{
	using Mask = unsigned;
	inline constexpr Mask Dir = 1u << 0;
	inline constexpr Mask Point = 1u << 1;
	inline constexpr Mask Spot = 1u << 2;
	inline constexpr Mask All = Dir | Point | Spot;
}

//Plain data plus upload. Lights beyond kMaxPointLights / kMaxSpotLights are ignored on upload.
struct LightSet
{
	std::optional<DirLight> dir;
	std::vector<PointLight> point;
	std::vector<SpotLight> spot;

	//The shader must already be in use.
	void Upload(const ShaderProgram& shader, LightKind::Mask kinds = LightKind::All) const;
};