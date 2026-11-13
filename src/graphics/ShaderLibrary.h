#pragma once

#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "graphics/ShaderProgram.h"

class ShaderLibrary
{
	public:
		explicit ShaderLibrary(std::filesystem::path shadersRoot);

		//stages: file names relative to the root (vertex, fragment[, geometry]).
		//Loading an existing name replaces it only if the new program compiles.
		ShaderProgram& Load(
			const std::string& name,
			const std::vector<std::filesystem::path>& stages,
			bool preprocess = true);

		ShaderProgram& Get(const std::string& name) const; //throws if missing
		bool Has(const std::string& name) const { return shaders.contains(name); }
		void Unload(const std::string& name) { shaders.erase(name); }

		void SetDefines(ShaderDefines d) { defines = std::move(d); }

	private:
		std::filesystem::path root;
		std::unordered_map<std::string, std::unique_ptr<ShaderProgram>> shaders;

		ShaderDefines defines;
};
