#pragma once

#include <string>
#include <vector>

#include "controllers/IController.h"
#include "input/Button.h"
#include "input/InputHandler.h"

//Turns keys into clip requests and the mouse into turning. The clip decides how fast and in which direction
//the object moves (see ClipSettings), so a key picks a clip, not a speed.
//The InputHandler must outlive the controller.
class InputController : public IController
{
	public:
		//Movement bindings are ignored while the current clip blocks movement; one movement clip is
		//requested per frame. Actions are never filtered here: the state machine decides whether they are accepted.
		enum class Role { Movement, Action };

		//Held: every frame the key is down (a held movement key keeps its clip going).
		//Pressed: once, on the frame the key goes down.
		enum class Trigger { Held, Pressed, Released };

		struct Binding
		{
			Button button;
			std::string clip;
			Role role = Role::Movement;
			Trigger trigger = Trigger::Held;
			bool force = true; //start at once instead of waiting for the current run to end
		};

		struct Look
		{
			float degreesPerPixel = 0.1f; //heading change per pixel of horizontal movement; 0 disables looking
			std::string leftClip, rightClip; //turning in place; both empty: no clips
			float holdTime = 0.15f; //seconds a clip stays after the input stops: sparse mouse events must not make it flicker
		};

		struct Config
		{
			std::vector<Binding> bindings; //for movement, the first held binding wins
			bool stopOnRelease = true; //when the last movement key goes up, return to idle at once; false: the run finishes
			Look look;
		};

		InputController(const InputHandler& input, Config config);

		void Update(AnimatedObject& object, float dt) override;
		void OnAttach(const AnimatedObject& object) override;

	private:
		bool IsActive(const Binding& binding) const;
			
		bool hadMovement = false;

		const InputHandler& input;
		Config config;

		float turnHold = 0.f;
		bool turningRight = false;
};