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

		void Update(Camera& cam, const glm::vec3& target, float headingDegrees, const InputHandler& input) const
		{
			cam.SetOrientation(headingDegrees, cam.Pitch());
			cam.Rotate(0.f, input.MouseDelta().y * sensitivity);
			cam.SetPosition(target + glm::vec3(0.f, height, 0.f) - cam.Front() * distance);
		}
};