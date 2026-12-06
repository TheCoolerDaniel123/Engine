#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

class RigidBody;

//One instance per kinematic body, walking physics
//The body itself is not moved: pass the returned position to RigidBody::MoveKinematic.
class KinematicMotor
{
	public:
		struct Config
		{
			float stepHeight = 0.3f; //the highest ledge that is stepped onto; also how far the body follows the ground downhill
			float maxSlopeDegrees = 50.f; //steeper ground is not stood on: the body slides down it
			float gravity = 9.81f; //units per second squared
			float maxFallSpeed = 50.f; //units per second
		};

		explicit KinematicMotor(const Config& config);

		//Returns the position to move the body to.
		glm::vec3 Move(const RigidBody& body, const glm::vec3& position, const glm::quat& rotation, const glm::vec3& motion, float dt);

		//Forgets the falling speed and the ground: call after the body was teleported.
		void Reset();

		bool Grounded() const { return grounded; }

	private:
		Config config;
		float minGroundNormalY; //cosine of the steepest slope that can be stood on
		float velocityY = 0.f; //never positive: no jump yet
		bool grounded = false;
};