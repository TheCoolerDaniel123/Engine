#pragma once

#include <glm/glm.hpp>

#include "camera/Camera.h"
#include "input/InputHandler.h"

class FollowCameraController
{
	public:
		float sensitivity = 0.1f;
		float distance = 3.f;
		float height = 1.f;

		// Returns the yaw delta (degrees) so the target object can decide whether to turn.
		float Update(Camera& cam, const glm::vec3& target, const InputHandler& input) const
		{
			const glm::vec2 d = input.MouseDelta();
			const float yawDelta = d.x * sensitivity;

			cam.Rotate(yawDelta, d.y * sensitivity);
			cam.SetPosition(target + glm::vec3(0.f, height, 0.f) - cam.Front() * distance);

			return yawDelta;
		}
};