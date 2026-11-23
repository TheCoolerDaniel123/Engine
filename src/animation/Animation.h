#pragma once

#include <cstddef>
#include <filesystem>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include <glm/glm.hpp>

#include "animation/BoneTrack.h"
#include "graphics/model/Skeleton.h"

struct NodeData
{
	std::string name;
	glm::mat4 transform{ 1.f };
	std::vector<NodeData> children;
};

//One animation clip. Immutable after loading: share it as std::shared_ptr<const Animation>.
class Animation
{
	public:
		//Throws std::runtime_error. clipIndex selects the clip if the file contains several.
		static Animation Load(const std::filesystem::path& path, std::size_t clipIndex = 0);

		const std::string& Name() const { return name; }
		float DurationTicks() const { return durationTicks; }
		float TicksPerSecond() const { return ticksPerSecond; }
		float DurationSeconds() const { return durationTicks / ticksPerSecond; }

		const NodeData& Root() const { return root; }
		const BoneTrack* FindTrack(std::string_view nodeName) const; //nullptr if the node has no keyframes

		//Names of the bones in that have no node in this animation's hierarchy
		//Such bones would not be driven, so the clip does not fit that skeleton 
		std::vector<std::string> MissingBones(const BoneMap& bones) const;

	private:
		Animation() = default;

		std::string name;
		float durationTicks = 0.f;
		float ticksPerSecond = 25.f;
		NodeData root;
		std::vector<BoneTrack> tracks;
		std::unordered_map<std::string, std::size_t> trackIndex;
};