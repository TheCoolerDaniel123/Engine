#pragma once

#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>

#include "graphics/model/ModelLoader.h"

class TextureLibrary;
class Animation;

//Loads models once and shares them between objects. Must be declared after the TextureLibrary it uses.
class ModelLibrary
{
	public:
		ModelLibrary(std::filesystem::path modelsRoot, TextureLibrary& textures);

		ModelLibrary(const ModelLibrary&) = delete;
		ModelLibrary& operator=(const ModelLibrary&) = delete;

		//`path` is relative to the models root. Throws std::runtime_error (see LoadModel).
		//The same path returns the same object while someone still uses it;
		//the model is freed when the last shared_ptr dies.
		std::shared_ptr<const Model> Load(const std::filesystem::path& path);
		std::shared_ptr<const Animation> LoadAnimation(const std::filesystem::path& path, std::size_t clipIndex = 0);

	private:
		std::filesystem::path root;
		TextureLibrary& textures;
		std::unordered_map<std::string, std::weak_ptr<const Model>> cache;
		std::unordered_map<std::string, std::weak_ptr<const Animation>> animationCache;
};
