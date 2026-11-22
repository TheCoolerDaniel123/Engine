#include "TextureLibrary.h"

#include <format>

std::shared_ptr<Texture> TextureLibrary::Cached(const std::string& key, auto&& create)
{
	if (const auto it = cache.find(key); it != cache.end())
		if (auto alive = it->second.lock())
			return alive;

	std::erase_if(cache, [](const auto& entry) { return entry.second.expired(); });

	auto texture = std::make_shared<Texture>(create());
	cache[key] = texture;
	return texture;
}

std::shared_ptr<Texture> TextureLibrary::Load2D(const std::filesystem::path& path, const Texture2DParams& p)
{
	const auto full = (root / path).lexically_normal();
	const auto key = std::format("2d|{}|f{}s{}m{}|{}|{}|{}", full.generic_string(),
		p.flipVertically, p.srgb, p.mipmaps, p.minFilter, p.magFilter, p.wrap);

	return Cached(key, [&] { return Texture::Load2D(full, p); });
}

std::shared_ptr<Texture> TextureLibrary::LoadCube(const std::array<std::filesystem::path, 6>& faces, bool srgb)
{
	std::array<std::filesystem::path, 6> full;
	std::string key = std::format("cube|s{}", srgb);
	for (std::size_t i = 0; i < 6; ++i)
	{
		full[i] = (root / faces[i]).lexically_normal();
		key += "|" + full[i].generic_string();
	}

	return Cached(key, [&] { return Texture::LoadCube(full, srgb); });
}
