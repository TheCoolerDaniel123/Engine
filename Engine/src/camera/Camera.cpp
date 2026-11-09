#include "Camera.h"

#include <algorithm>
#include <cmath>

#include <glm/gtc/matrix_transform.hpp>

glm::mat4 Camera::View() const
{
	return glm::lookAt(position, position + front, up);
}

glm::mat4 Camera::Projection() const
{
	return glm::perspective(glm::radians(fov), aspect, nearPlane, farPlane);
}

void Camera::SetFovLimits(float minDeg, float maxDeg)
{
	fovMin = minDeg;
	fovMax = maxDeg;
	SetFov(fov);
}

void Camera::SetFov(float degrees)
{
	fov = std::clamp(degrees, fovMin, fovMax);
}

void Camera::SetPitchLimits(float minDeg, float maxDeg)
{
	pitchMin = std::max(minDeg, -89.f); 
	pitchMax = std::min(maxDeg, 89.f);
	SetOrientation(yaw, pitch);
}

void Camera::SetOrientation(float yawDeg, float pitchDeg)
{
	yaw = std::fmod(yawDeg, 360.f);
	pitch = std::clamp(pitchDeg, pitchMin, pitchMax);
	UpdateVectors();
}

void Camera::Rotate(float yawDeltaDeg, float pitchDeltaDeg)
{
	SetOrientation(yaw + yawDeltaDeg, pitch + pitchDeltaDeg);
}

void Camera::UpdateVectors()
{
	const float y = glm::radians(yaw);
	const float p = glm::radians(pitch);

	front = glm::normalize(glm::vec3(std::cos(y) * std::cos(p), std::sin(p), std::sin(y) * std::cos(p)));
	right = glm::normalize(glm::cross(front, worldUp));
	up = glm::normalize(glm::cross(right, front));
}