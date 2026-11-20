#pragma once

#include <glm/glm.hpp>

class Camera
{
	public:
		glm::mat4 View() const;
		glm::mat4 Projection() const;

		void SetPosition(const glm::vec3& p) { position = p; }
		void SetAspect(float a) { aspect = a; }
		void SetClipPlanes(float nearP, float farP) { nearPlane = nearP; farPlane = farP; }

		void SetFovLimits(float minDeg, float maxDeg); 
		void SetFov(float degrees);

		void SetPitchLimits(float minDeg, float maxDeg);
		void SetOrientation(float yawDeg, float pitchDeg);
		void Rotate(float yawDeltaDeg, float pitchDeltaDeg);

		const glm::vec3& Position() const { return position; }
		const glm::vec3& Front() const { return front; }
		const glm::vec3& Right() const { return right; }
		const glm::vec3& Up() const { return up; }

		float Yaw() const { return yaw; }
		float Pitch() const { return pitch; }
		float Fov() const { return fov; }
		float Aspect() const { return aspect; }

	private:
		void UpdateVectors();

		static inline const glm::vec3 worldUp{ 0.f, 1.f, 0.f };

		glm::vec3 position{ 0.f };
		glm::vec3 front{ 0.f, 0.f, -1.f };
		glm::vec3 right{ 1.f, 0.f, 0.f };
		glm::vec3 up{ 0.f, 1.f, 0.f };

		float yaw = -90.f;
		float pitch = 0.f;
		float pitchMin = -89.f, pitchMax = 89.f;

		float fov = 45.f;
		float fovMin = 1.f, fovMax = 45.f;

		float aspect = 16.f / 9.f;
		float nearPlane = 0.1f;
		float farPlane = 100.f;
};

