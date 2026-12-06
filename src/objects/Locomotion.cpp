#include "objects/Locomotion.h"

#include <stdexcept>
#include <utility>

#include <glm/gtc/quaternion.hpp>

#include "objects/SceneObject.h"
#include "physics/CollideAndSlide.h"

void Locomotion::SetMotor(const KinematicMotor::Config& config)
{
	const RigidBody* body = object.Body();
	if (!body || body->Type() != BodyType::Kinematic)
		throw std::logic_error("Locomotion::SetMotor: the object needs a kinematic body");
	motor.emplace(config);
}

void Locomotion::Reset()
{
	pendingTurn = 0.f;
	if (motor)
		motor->Reset();
}

void Locomotion::Update(const glm::vec3& localMotion, float turnDegrees, float dt)
{
	const float totalTurn = std::exchange(pendingTurn, 0.f) + turnDegrees;
	if (dt <= 0.f)
		return;

	const bool turns = totalTurn != 0.f;
	const bool moves = localMotion != glm::vec3(0.f);
	if (!turns && !moves && !motor)
		return; //a motor acts every frame: gravity does not wait for input

	//Position() and Rotation() return the commanded pose of a kinematic body, not a stepped one,
	//so the movement per frame does not depend on the physics rate.
	glm::quat rotation = object.Rotation();
	if (turns)
	{
		const glm::quat yaw = glm::angleAxis(-glm::radians(totalTurn), glm::vec3(0.f, 1.f, 0.f));
		rotation = glm::normalize(yaw * rotation);
	}

	const glm::vec3 motion = rotation * localMotion;
	glm::vec3 position = object.Position();
	if (const RigidBody* body = object.Body())
		position = motor ? motor->Move(*body, position, rotation, motion, dt)
		: CollideAndSlide(*body, position, rotation, motion);
	else
		position += motion;

	object.Move(position, rotation);
}