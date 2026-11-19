#pragma once

#include <filesystem>
#include <string>
#include <unordered_map>

#include <glm/mat4x4.hpp>

#include "Model.h"
#include "Skeleton.h"

class TextureLibrary;

struct ImportedModel
{
	Model model;
	BoneMap bones;

	bool IsAnimated() const { return !bones.empty(); }
};

//Throws std::runtime_error if the file can't be imported.
//Textures are looked up next to the model file; a missing texture is a warning, not an error.
ImportedModel LoadModel(const std::filesystem::path& path, TextureLibrary& textures);

