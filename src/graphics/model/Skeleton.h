#pragma once

#include <cstddef>
#include <string>
#include <unordered_map>

#include <glm/mat4x4.hpp>

inline constexpr std::size_t kMaxBones = 100; //automatically injected to shaders by ShaderDefines

struct BoneInfo
{
	int id;
	glm::mat4 offset;
};

using BoneMap = std::unordered_map<std::string, BoneInfo>;