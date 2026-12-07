#pragma once

#include <optional>

#include <glm/glm.hpp>

#include "physics/KinematicMotor.h"

class SceneObject;

//Moves a SceneObject by intent; the object slides along walls,
//and with a motor it also falls, stands on the ground, steps up ledges and walks slopes.
class Locomotion
{
	public:
		explicit Locomotion(SceneObject& owner): object(owner) {}

		//Gives the object gravity and ground following (see KinematicMotor).
		//Throws std::logic_error unless the object has a kinematic body.
		void SetMotor(const KinematicMotor::Config& config);

	
		void Turn(float degrees) { pendingTurn += degrees; }

		//Call after the object was teleported: forgets the falling speed and the ground.
		void Reset();

		void Update(const glm::vec3& localMotion, float turnDegrees, float dt);

		bool HasMotor() const { return motor.has_value(); }
		bool Grounded() const { return motor && motor->Grounded(); }

	private:
		SceneObject& object;
		std::optional<KinematicMotor> motor;
		float pendingTurn = 0.f;
};