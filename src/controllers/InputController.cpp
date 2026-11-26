#include "controllers/InputController.h"

#include <utility>
#include <format>
#include <stdexcept>

#include "objects/AnimatedObject.h"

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

void InputController::Update(AnimatedObject& object, float /*dt*/)
{
	const AnimationStateMachine& machine = object.GetStateMachine();
	const ClipSettings& current = machine.CurrentSettings();

	if (config.mouseTurn != 0.f && !current.blocksLook)
		object.Turn(input.MouseDelta().x * config.mouseTurn);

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

	if (!movementBlocked) //a blocking clip keeps what was held before it: its keys are ignored, not released
	{
		if (config.stopOnRelease && hadMovement && !movementRequested)
			object.RequestIdle();
		hadMovement = movementRequested;
	}
}

void InputController::OnAttach(const AnimatedObject& object)
{
	const AnimationSet& clips = object.GetStateMachine().Clips();
	for (const Binding& binding : config.bindings)
		if (!clips.Find(binding.clip))
			throw std::invalid_argument(std::format(
				"InputController: key {} is bound to the unknown clip '{}'", binding.button.code, binding.clip));
}