#pragma once

#include <glm/glm.hpp>

//keep sync with vertex_layout.glsl
namespace VertexAttr
{
	using Mask = unsigned;

	inline constexpr Mask Position = 1u << 0; //location 0
	inline constexpr Mask Normal = 1u << 1; //location 1
	inline constexpr Mask TexCoords = 1u << 2; //location 2
	inline constexpr Mask Color = 1u << 3; //location 3
	inline constexpr Mask Tangents = 1u << 4; //locations 4 (tangent) and 5 (bitangent)
	inline constexpr Mask Bones = 1u << 5; //locations 6 (ids) and 7 (weights)
}

struct Vertex
{
	glm::vec3 position{ 0.f };
	glm::vec3 normal{ 0.f };
	glm::vec2 uv{ 0.f };
	glm::vec3 color{ 0.f };
	glm::vec3 tangent{ 0.f };
	glm::vec3 bitangent{ 0.f };
	glm::ivec4 boneIds{ -1 };
	glm::vec4 boneWeights{ 0.f };

	//Up to 4 bones per vertex; extra influences are ignored.
	void AddBone(int id, float weight)
	{
		for (int i = 0; i < 4; ++i)
			if (boneIds[i] < 0) { boneIds[i] = id; boneWeights[i] = weight; return; }
	}
};