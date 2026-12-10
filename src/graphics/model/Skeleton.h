#pragma once

#include <cstddef>
#include <string>
#include <unordered_map>

#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

inline constexpr std::size_t kMaxBones = 100; //automatically injected to shaders by ShaderDefines

struct BoneInfo
{
	int id;
	glm::mat4 offset;
	int parent = -1; //id of the nearest ancestor that is a bone, -1 for the root of the skeleton
	glm::vec3 bindPosition{ 0.f }; //the joint in the space the model is drawn in, in the bind pose
};

using BoneMap = std::unordered_map<std::string, BoneInfo>;