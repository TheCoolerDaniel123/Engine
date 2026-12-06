#include "controllers/InputController.h"

#include <utility>
#include <format>
#include <stdexcept>
#include <algorithm>
#include <cmath>

#include "objects/AnimatedObject.h"

namespace
{
	constexpr float kTurnDeadZone = 1.f; //pixels per frame
}

InputController::InputController(const InputHandler& inputHandler, Config cfg):
	input(inputHandler), config(std::move(cfg)) {}

bool InputController::IsActive(const Binding& binding) const
{
	switch (binding.trigger)
	{
		case Trigger::Held: return input.ButtonDown(binding.button);
		case Trigger::Pressed: return input.ButtonPressed(binding.button);
		case Trigger::Released: return input.ButtonReleased(binding.button);
	}
	return false;
}

void InputController::Update(AnimatedObject& object, float dt)
{
	const AnimationStateMachine& machine = object.GetStateMachine();
	const ClipSettings& current = machine.CurrentSettings();

	const float mouseX = input.MouseDelta().x;
	const bool mouseTurns = config.look.degreesPerPixel != 0.f && !current.blocksLook;
	if (mouseTurns)
		object.Turn(mouseX * config.look.degreesPerPixel);

	const bool movementBlocked = current.blocksMovement;
	bool movementRequested = false;

	for (const Binding& binding : config.bindings)
	{
		if (binding.role == Role::Movement && (movementBlocked || movementRequested))
			continue;
		if (!IsActive(binding))
			continue;

		object.Request(binding.clip, binding.force);
		if (binding.role == Role::Movement)
			movementRequested = true;
	}

	//Turning in place: from idle (or while a turn clip itself plays), never over another clip.
	bool turnRequested = false;
	if (mouseTurns && !movementBlocked && !movementRequested && !config.look.leftClip.empty() && !config.look.rightClip.empty())
	{
		const std::string& playing = machine.CurrentClip().name;
		const bool mayTurn = machine.IsIdle() || playing == config.look.leftClip || playing == config.look.rightClip;

		if (std::abs(mouseX) > kTurnDeadZone)
		{
			turnHold = config.look.holdTime;
			turningRight = mouseX > 0.f;
		}
		else
			turnHold = std::max(0.f, turnHold - dt);

		if (mayTurn && turnHold > 0.f)
		{
			object.Request(turningRight ? config.look.rightClip : config.look.leftClip, true);
			turnRequested = true;
		}
	}
	else
		turnHold = 0.f;

	//A turn clip counts as movement here: when it ends, the object returns to idle at once.
	const bool active = movementRequested || turnRequested;
	if (!movementBlocked) //a blocking clip keeps what was held before it: its keys are ignored, not released
	{
		if (config.stopOnRelease && hadMovement && !active)
			object.RequestIdle();
		hadMovement = active;
	}
}

void InputController::OnAttach(const AnimatedObject& object)
{
	const AnimationSet& clips = object.GetStateMachine().Clips();
	for (const Binding& binding : config.bindings)
		if (!clips.Find(binding.clip))
			throw std::invalid_argument(std::format(
				"InputController: key {} is bound to the unknown clip '{}'", binding.button.code, binding.clip));

	for (const std::string* name : { &config.look.leftClip, &config.look.rightClip })
		if (!name->empty() && !clips.Find(*name))
			throw std::invalid_argument(std::format("InputController: unknown turn clip '{}'", *name));
}