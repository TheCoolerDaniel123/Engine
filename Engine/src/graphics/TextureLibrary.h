#pragma once

#include <array>
#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>

#include "graphics/Texture.h"

class TextureLibrary
{
	public:
		explicit TextureLibrary(std::filesystem::path texturesRoot) : root(std::move(texturesRoot)) {}

		//Same path + params returns the same object while someone still uses it;
		//the texture is freed when the last shared_ptr dies.
		std::shared_ptr<Texture> Load2D(const std::filesystem::path& path, const Texture2DParams& params = {});
		std::shared_ptr<Texture> LoadCube(const std::array<std::filesystem::path, 6>& faces, bool srgb = false);

	private:
		std::shared_ptr<Texture> Cached(const std::string& key, auto&& create);

		std::filesystem::path root;
		std::unordered_map<std::string, std::weak_ptr<Texture>> cache;
};

