#include "graphics/model/ModelLibrary.h"

#include <utility>

ModelLibrary::ModelLibrary(
	std::filesystem::path modelsRoot, TextureLibrary& texturesLibrary):
	root(std::move(modelsRoot)), textures(texturesLibrary) {}

std::shared_ptr<const Model> ModelLibrary::Load(const std::filesystem::path& path)
{
	const auto full = (root / path).lexically_normal();
	const auto key = full.generic_string();

	if (const auto it = cache.find(key); it != cache.end())
		if (auto alive = it->second.lock())
			return alive;

	std::erase_if(cache, [](const auto& entry) { return entry.second.expired(); });

	std::shared_ptr<const Model> model = std::make_shared<Model>(LoadModel(full, textures));
	cache[key] = model;
	return model;
}
