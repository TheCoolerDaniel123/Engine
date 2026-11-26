#pragma once

#include <glm/glm.hpp>

#include "camera/Camera.h"
#include "input/InputHandler.h"
#include "input/Button.h"

class FreeCameraController
{
	public:
		struct Keys
		{
			Button forward = Button::Key(GLFW_KEY_W);
			Button back = Button::Key(GLFW_KEY_S);
			Button left = Button::Key(GLFW_KEY_A);
			Button right = Button::Key(GLFW_KEY_D);
		};

		float speed = 2.5f;
		float sensitivity = 0.1f;
		Keys keys;

		//TODO: replace direct key polling with input actions/movement intent
		//(decouples the controller from GLFW and makes it testable without a window)
		void Update(Camera& cam, const InputHandler& input, float dt) const
		{
			const glm::vec2 d = input.MouseDelta();
			cam.Rotate(d.x * sensitivity, d.y * sensitivity);

			glm::vec3 move{ 0.f };
			if (input.ButtonDown(keys.forward)) move += cam.Front();
			if (input.ButtonDown(keys.back))    move -= cam.Front();
			if (input.ButtonDown(keys.right))   move += cam.Right();
			if (input.ButtonDown(keys.left))    move -= cam.Right();

			if (glm::dot(move, move) > 0.f)
				cam.SetPosition(cam.Position() + glm::normalize(move) * speed * dt);

			cam.SetFov(cam.Fov() - input.Scroll().y);
		}
};