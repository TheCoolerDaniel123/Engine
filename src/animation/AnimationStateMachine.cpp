#include "AnimationStateMachine.h"

#include <algorithm>
#include <stdexcept>
#include <utility>
#include <format>

#include "core/Log.h"

AnimationStateMachine::AnimationStateMachine(std::shared_ptr<const AnimationSet> clips, std::uint32_t seed):
	set(std::move(clips)), rng(seed)
{
	if (!set || set->Idle().empty())
		throw std::invalid_argument("AnimationStateMachine: the set needs at least one idle clip");

	Start(set->Idle().front());

	if (const auto& air = set->Air())
	{
		fallIndex = set->Find(air->fall);
		if (!air->land.empty())
			landIndex = set->Find(air->land);
	}
}

std::size_t AnimationStateMachine::Start(std::size_t index, float elapsed)
{
	const AnimationSet::Clip& clip = set->At(index);
	current = index;
	runTimer.Reset(clip.animation->DurationSeconds() * clip.settings.cycles);
	runTimer.Update(elapsed);
	repeats = 0;
	queued.reset();
	immediate = false;
	return index;
}

bool AnimationStateMachine::Request(std::string_view name, bool force)
{
	const auto index = set->Find(name);
	if (!index)
	{
		if (reportedUnknown.insert(std::string(name)).second)
			Log::Message(std::format("Unknown animation clip '{}'", name), Log::LOG_WARNING);
		return false;
	}

	if (airborne)
		return false; //the fall is imposed by the object's state: requests do not queue behind it

	if (*index == current)
	{
		sustained = true; //a held key asks for its clip every frame: keep it going, never restart it
		return true;
	}

	if (CurrentSettings().uninterruptible)
	{
		if (!set->At(*index).settings.queueable)
			return false;
		queued = index;
		immediate = false;
		return true;
	}

	queued = index;
	immediate = force;
	return true;
}

void AnimationStateMachine::RequestIdle()
{
	if (airborne || CurrentSettings().uninterruptible || queued)
		return;

	if (IsIdle())
		return; //already idle: do not restart it

	queued = NextIdle();
	immediate = true;
}

std::optional<std::size_t> AnimationStateMachine::Update(float dt)
{
	const bool sustain = std::exchange(sustained, false);
	
	if (airborne && current != *fallIndex) return Start(*fallIndex, dt); //the fall replaces whatever plays

	if (queued && immediate) return Start(*queued, dt);

	if (!runTimer.Update(dt)) return std::nullopt;

	if (airborne) return std::nullopt; //the fall loops until the ground is touched

	//The run is over, the timer has already begun the next one
	if (queued) return Start(*queued, dt);

	if (sustain) return std::nullopt; //still requested: another run of the same clip, the animator keeps looping

	const ClipSettings& settings = CurrentSettings();
	if (repeats < settings.maxRepeats && Chance(settings.repeatChance))
	{
		++repeats;
		return std::nullopt;
	}

	const std::size_t next = NextIdle();
	if (next == current) //the same idle clip again: a new run has already begun
	{
		repeats = 0;
		return std::nullopt;
	}
	return Start(next, dt);
}

std::size_t AnimationStateMachine::NextIdle()
{
	const auto& idle = set->Idle();
	if (idle.size() == 1) return idle.front();

	const auto it = std::ranges::find(idle, current);
	const bool inIdle = it != idle.end();
	const std::size_t position = inIdle ? static_cast<std::size_t>(it - idle.begin()) : 0;

	if (order == IdleOrder::Sequential) return idle[inIdle ? (position + 1) % idle.size() : 0];

	//Random: any idle clip except the current one
	const std::size_t candidates = idle.size() - (inIdle ? 1 : 0);
	std::size_t pick = std::uniform_int_distribution<std::size_t>(0, candidates - 1)(rng);
	if (inIdle && pick >= position) ++pick;
	return idle[pick];
}

void AnimationStateMachine::SetGrounded(bool grounded, float dt)
{
	const auto& air = set->Air();
	if (!air)
		return;

	if (!grounded)
	{
		airTime += dt;
		airborne = airTime >= air->fallDelay;
		return;
	}

	if (airborne)
	{
		//Touching the ground: out of the fall, into the landing clip or straight to idle.
		//Whatever was requested during this frame gives way.
		airborne = false;
		queued = (landIndex && airTime >= air->landMinAirTime) ? *landIndex : NextIdle();
		immediate = true;
	}
	airTime = 0.f;
}

bool AnimationStateMachine::Chance(float probability)
{
	return std::uniform_real_distribution<float>(0.f, 1.f)(rng) < probability;
}

bool AnimationStateMachine::IsIdle() const
{
	const auto& idle = set->Idle();
	return std::ranges::find(idle, current) != idle.end();
}