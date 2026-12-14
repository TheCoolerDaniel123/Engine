#include "graphics/model/ModelLibrary.h"
#include "animation/Animation.h"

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

std::shared_ptr<const Animation> ModelLibrary::LoadAnimation(const std::filesystem::path& path, std::size_t clipIndex)
{
	const auto full = (root / path).lexically_normal();
	const auto key = std::format("{}#{}", full.generic_string(), clipIndex);

	if (const auto it = animationCache.find(key); it != animationCache.end())
		if (auto alive = it->second.lock())
			return alive;

	std::erase_if(animationCache, [](const auto& entry) { return entry.second.expired(); });

	auto animation = std::make_shared<const Animation>(Animation::Load(full, clipIndex));
	animationCache[key] = animation;
	return animation;
}