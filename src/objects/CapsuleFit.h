#pragma once

#include <memory>
#include <optional>

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

#include "core/Aabb.h"
#include "physics/CollisionShape.h"

//A capsule fitted around a model, for characters whose pose is at their feet.
struct CapsuleFit
{
	std::shared_ptr<CollisionShape> shape; //origin at the feet: the capsule stands on y = 0 of the object's pose
	glm::vec3 visualOffset{ 0.f }; //for Visual::offset: the model's lowest point lands on y = 0, its origin (or `center`) on the axis
	float height = 0.f; //world units
	float radius = 0.f;
};

//`bounds` are the model's (Model::Bounds()); rotation and scale are the Visual's they will be used with.
//Assumes the visual rotation is about the vertical axis. The radius defaults to half of the smaller horizontal
//size (for a humanoid in a T-pose that is the depth, not the arm span); pass one to override it.
//Throws std::invalid_argument for empty bounds or a zero size.
CapsuleFit FitCapsule(
	const Aabb& bounds, const glm::quat& visualRotation, const glm::vec3& visualScale,
	std::optional<float> radius = std::nullopt, std::optional<glm::vec2> center = std::nullopt);