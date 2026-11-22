#include "ShaderLibrary.h"
#include "core/Log.h"

#include <format>
#include <stdexcept>

ShaderLibrary::ShaderLibrary(std::filesystem::path shadersRoot) : root(std::move(shadersRoot)) {}

ShaderProgram& ShaderLibrary::Load(
	const std::string& name,
	const std::vector<std::filesystem::path>& stages,
	bool preprocess)
{
	std::vector<std::filesystem::path> fullPaths;
	fullPaths.reserve(stages.size());
	for (const auto& stage : stages)
		fullPaths.push_back((root / stage).lexically_normal());

	//build first: if it throws, an already loaded shader with this name stays untouched
	auto program = std::make_unique<ShaderProgram>(fullPaths, root, preprocess, defines);

	auto& slot = shaders[name];
	slot = std::move(program);

	Log::Message(std::format("Shader '{}' loaded", name), Log::LOG_INIT);
	return *slot;
}

ShaderProgram& ShaderLibrary::Get(const std::string& name) const
{
	const auto it = shaders.find(name);
	if (it == shaders.end())
		throw std::runtime_error(std::format("Shader '{}' is not loaded", name));
	return *it->second;
}