#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <random>
#include <string_view>
#include <set>
#include <string>

#include "animation/AnimationSet.h"
#include "core/CountdownTimer.h"

//Decides which clip of an AnimationSet an object plays: idle rotation, requests, queue, repeats
//One instance per object.
class AnimationStateMachine
{
	public:
		enum class IdleOrder { Sequential, Random };

		//Starts the first idle clip. Throws std::invalid_argument if the set has none.
		explicit AnimationStateMachine(std::shared_ptr<const AnimationSet> clips, std::uint32_t seed = std::random_device{}());

		void SetIdleOrder(IdleOrder newOrder) { order = newOrder; }

		//Asks for a clip by name. Returns false (and changes nothing) if the name is unknown, or if the current clip
		//is uninterruptible and the requested one is not queueable. Otherwise the clip is queued to start when the
		//current run ends; with `force` it starts on the next Update (ignored behind an uninterruptible clip)
		bool Request(std::string_view name, bool force = false);
		//Return to the idle rotation at once, like a run that has just ended. Does nothing if an idle clip is
		//already playing, if the current clip is uninterruptible (its run finishes and the idle rotation follows
		//by itself), or if a clip is queued.
		void RequestIdle();

		bool IsIdle() const;

		//Advances the run timer; dt in seconds, the scaled delta. Returns the index of the clip that has just
		//started (the owner must play it from the beginning), or nullopt if the current clip simply goes on.
		std::optional<std::size_t> Update(float dt);

		//Tells the machine whether the object stands on the ground. Forces falling clip on fall and landig if on the ground
		void SetGrounded(bool grounded, float dt);

		std::size_t CurrentIndex() const { return current; }
		const AnimationSet::Clip& CurrentClip() const { return set->At(current); }
		const ClipSettings& CurrentSettings() const { return CurrentClip().settings; }

		float RunProgress() const { return runTimer.Progress(); } //0..1 within the current run
		const AnimationSet& Clips() const { return *set; }

	private:
		std::size_t Start(std::size_t index, float elapsed = 0.f);
		std::size_t NextIdle();
		bool Chance(float probability);

		std::shared_ptr<const AnimationSet> set;
		std::minstd_rand rng;
		IdleOrder order = IdleOrder::Sequential;

		std::size_t current = 0;
		CountdownTimer runTimer{ 0.f, true }; //repeating: the leftover of a frame carries into the next run
		unsigned repeats = 0;

		std::optional<std::size_t> queued;
		bool immediate = false; //the queued clip starts on the next Update instead of waiting
		bool sustained = false; //the current clip was requested again since the last Update

		std::optional<std::size_t> fallIndex, landIndex;
		float airTime = 0.f; //seconds since the object left the ground
		bool airborne = false; //the fall clip is imposed

		std::set<std::string, std::less<>> reportedUnknown; //each unknown name is reported once
};