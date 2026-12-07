#include "animation/AnimationSet.h"

#include <format>
#include <stdexcept>
#include <utility>

void AnimationSet::Insert(std::string name, std::shared_ptr<const Animation> animation, const ClipSettings& settings, bool isIdle)
{
	if (!animation)
		throw std::invalid_argument("AnimationSet: no animation");
	if (name.empty())
		throw std::invalid_argument("AnimationSet: empty clip name");
	if (animation->DurationSeconds() <= 0.f)
		throw std::invalid_argument(std::format("AnimationSet: clip '{}' has no duration", name));
	if (settings.cycles <= 0.f)
		throw std::invalid_argument(std::format("AnimationSet: clip '{}' needs cycles > 0", name));
	if (!index.try_emplace(name, clips.size()).second)
		throw std::invalid_argument(std::format("AnimationSet: duplicate clip '{}'", name));

	if (isIdle) idleClips.push_back(clips.size());
	clips.push_back({ std::move(name), std::move(animation), settings });
}

std::optional<std::size_t> AnimationSet::Find(std::string_view name) const
{
	const auto it = index.find(name);
	if (it == index.end()) return std::nullopt;
	return it->second;
}

void AnimationSet::SetAirClips(AirClips clips)
{
	if (!Find(clips.fall))
		throw std::invalid_argument(std::format("AnimationSet: unknown fall clip '{}'", clips.fall));
	if (!clips.land.empty() && !Find(clips.land))
		throw std::invalid_argument(std::format("AnimationSet: unknown landing clip '{}'", clips.land));
	air = std::move(clips);
}