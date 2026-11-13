#pragma once

#include <filesystem>
#include <string>
#include <unordered_map>

#include <glm/mat4x4.hpp>

#include "graphics/Model.h"

class TextureLibrary;

struct BoneInfo
{
	int id;
	glm::mat4 offset;
};

struct ImportedModel
{
	Model model;
	std::unordered_map<std::string, BoneInfo> bones;

	bool IsAnimated() const { return !bones.empty(); }
};

//Throws std::runtime_error if the file can't be imported.
//Textures are looked up next to the model file; a missing texture is a warning, not an error.
ImportedModel LoadModel(const std::filesystem::path& path, TextureLibrary& textures);

