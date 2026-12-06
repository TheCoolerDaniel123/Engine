#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

class RigidBody;

//Works out where a kinematic body ends up when it tries to move by `motion` from the given pose without passing
//through static geometry; by default only the horizontal part of the motion
glm::vec3 CollideAndSlide(const RigidBody& body,
	const glm::vec3& position, const glm::quat& rotation, const glm::vec3& motion, bool keepVertical = false);