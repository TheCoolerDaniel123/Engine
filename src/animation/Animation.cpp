#include "Animation.h"

#include <format>
#include <stdexcept>
#include <algorithm>
#include <string_view>
#include <unordered_set>

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>

#include "graphics/model/AssimpConvert.h"

namespace
{
	NodeData ReadNode(const aiNode& src)
	{
		NodeData node;
		node.name = src.mName.C_Str();
		node.transform = assimp_convert::ToGlm(src.mTransformation);
		node.children.reserve(src.mNumChildren);
		for (unsigned i = 0; i < src.mNumChildren; ++i)
			node.children.push_back(ReadNode(*src.mChildren[i]));
		return node;
	}

	void CollectNames(const NodeData& node, std::unordered_set<std::string_view>& names)
	{
		names.insert(node.name);
		for (const NodeData& child : node.children)
			CollectNames(child, names);
	}
}

Animation Animation::Load(const std::filesystem::path& path, std::size_t clipIndex)
{
	Assimp::Importer importer;
	const aiScene* scene = importer.ReadFile(path.string().c_str(), aiProcess_Triangulate);

	if (!scene || !scene->mRootNode)
		throw std::runtime_error(std::format("Failed to load animation '{}': {}", path.string(), importer.GetErrorString()));
	if (clipIndex >= scene->mNumAnimations)
		throw std::runtime_error(
			std::format("'{}' contains {} animation(s), clip {} was requested",
			path.string(), scene->mNumAnimations, clipIndex));

	const aiAnimation& clip = *scene->mAnimations[clipIndex];

	Animation result;
	result.name = clip.mName.C_Str();
	result.durationTicks = static_cast<float>(clip.mDuration);
	result.ticksPerSecond = clip.mTicksPerSecond > 0.0 ? static_cast<float>(clip.mTicksPerSecond) : 25.f;
	result.root = ReadNode(*scene->mRootNode);

	result.tracks.reserve(clip.mNumChannels);
	for (unsigned i = 0; i < clip.mNumChannels; ++i)
	{
		result.tracks.emplace_back(*clip.mChannels[i]);
		result.trackIndex[result.tracks.back().Name()] = i;
	}
	return result;
}

const BoneTrack* Animation::FindTrack(std::string_view nodeName) const
{
	const auto it = trackIndex.find(std::string(nodeName));
	return it == trackIndex.end() ? nullptr : &tracks[it->second];
}

std::vector<std::string> Animation::MissingBones(const BoneMap& bones) const
{
	std::unordered_set<std::string_view> names;
	CollectNames(root, names);

	std::vector<std::string> missing;
	for (const auto& [name, info] : bones)
		if (!names.contains(name))
			missing.push_back(name);

	std::ranges::sort(missing);
	return missing;
}