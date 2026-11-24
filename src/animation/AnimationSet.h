#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "animation/Animation.h"
#include "animation/ClipSettings.h"
#include "core/StringHash.h"

//The clips one kind of object can play, with their settings
//Fill it, then share it as std::shared_ptr<const AnimationSet>: it is read-only from then on
class AnimationSet
{
	public:
		struct Clip
		{
			std::string name;
			std::shared_ptr<const Animation> animation;
			ClipSettings settings;
		};

		//Throws std::invalid_argument for a null animation, an empty name or a duplicate name
		//Clips added with isIdle = true form the rotation that plays when nothing is requested, in addition order
		void Add(std::string name, std::shared_ptr<const Animation> animation, ClipSettings settings = {})
		{
			Insert(std::move(name), std::move(animation), settings, false);
		}
		//The same, and the clip joins the idle rotation: it plays when nothing is requested, in the order of addition.
		void AddIdle(std::string name, std::shared_ptr<const Animation> animation, ClipSettings settings = {})
		{
			Insert(std::move(name), std::move(animation), settings, true);
		}
		
		std::optional<std::size_t> Find(std::string_view name) const;

		std::size_t Size() const { return clips.size(); }
		const Clip& At(std::size_t index) const { return clips.at(index); }
		const std::vector<std::size_t>& Idle() const { return idleClips; }

	private:
		void Insert(std::string name, std::shared_ptr<const Animation> animation, const ClipSettings& settings, bool isIdle);

		std::vector<Clip> clips;
		std::vector<std::size_t> idleClips;
		std::unordered_map<std::string, std::size_t, StringHash, std::equal_to<>> index;
};
