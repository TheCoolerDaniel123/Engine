#include "physics/KinematicMotor.h"

#include <algorithm>
#include <cmath>
#include <optional>

#include "physics/CollideAndSlide.h"
#include "physics/RigidBody.h"

namespace
{
	constexpr float kSkin = 0.02f; //the gap kept between the body and the ground or a ceiling
	constexpr float kMinDistance = 1e-5f;

	constexpr float kProbeInward = 0.02f; //how far inside the surface the ray starts
	constexpr float kProbeHeight = 0.1f; //and how far above the contact point

	float MoveUp(const RigidBody& body, const glm::vec3& position, const glm::quat& rotation, float distance)
	{
		if (distance < kMinDistance)
			return 0.f;

		const auto hit = body.Sweep(position, rotation, glm::vec3(0.f, distance, 0.f));
		if (!hit)
			return distance;
		return std::max(0.f, hit->fraction * distance - kSkin);
	}

	struct Landing
	{
		float y; 
		std::optional<RigidBody::SweepHit> hit; //what is below it, if anything within reach
	};

	Landing MoveDown(const RigidBody& body, const glm::vec3& position, const glm::quat& rotation, float distance)
	{
		const glm::vec3 start = position + glm::vec3(0.f, kSkin, 0.f);
		const float length = distance + kSkin;

		const auto hit = body.Sweep(start, rotation, glm::vec3(0.f, -length, 0.f));
		if (!hit)
			return { position.y - distance, std::nullopt };

		const float travelled = std::max(0.f, hit->fraction * length - kSkin);
		return { start.y - travelled, hit };
	}

	float SurfaceNormalY(const RigidBody& body, const RigidBody::SweepHit& hit)
	{
		glm::vec3 normal = hit.normal;
		if (normal.y < 0.f)
			normal = -normal; //the sign is not guaranteed; a surface that can be stood on faces up

		const glm::vec3 outward(normal.x, 0.f, normal.z);
		const float outwardLength = glm::length(outward);
		if (outwardLength < 1e-4f)
			return normal.y; //nothing to look inside

		const glm::vec3 from = hit.point - outward / outwardLength * kProbeInward + glm::vec3(0.f, kProbeHeight, 0.f);
		const auto ray = body.RayCast(from, from - glm::vec3(0.f, 2.f * kProbeHeight, 0.f));
		return ray ? std::abs(ray->normal.y) : normal.y;
	}
}

KinematicMotor::KinematicMotor(const Config& cfg):
	config(cfg), minGroundNormalY(std::cos(glm::radians(cfg.maxSlopeDegrees))) {}

void KinematicMotor::Reset()
{
	velocityY = 0.f;
	grounded = false;
}

glm::vec3 KinematicMotor::Move(const RigidBody& body, const glm::vec3& position, const glm::quat& rotation, const glm::vec3& motion, float dt)
{
	const bool wasGrounded = grounded;

	velocityY = wasGrounded ? 0.f : std::max(velocityY - config.gravity * dt, -config.maxFallSpeed);

	glm::vec3 result = position;

	//1. Step up: only from the ground, and a ceiling limits how far.
	const float raised = wasGrounded ? MoveUp(body, result, rotation, config.stepHeight) : 0.f;
	result.y += raised;

	//2. Walk: slides along walls; anything lower than the raise is cleared.
	result = CollideAndSlide(body, result, rotation, motion);

	//3. Come down: undo the raise, add this frame's fall and, from the ground, up to a step more to keep following it.
	const float snap = wasGrounded ? config.stepHeight : 0.f;
	const float drop = raised + snap - velocityY * dt;
	const float before = result.y;
	const Landing landing = MoveDown(body, result, rotation, drop);
	result.y = landing.y;

	if (!landing.hit)
	{
		//Nothing below. From the ground that is a ledge: only the raise is undone, falling starts next frame.
		if (wasGrounded)
			result.y += snap;
		grounded = false;
		return result;
	}

	float normalY = std::abs(landing.hit->normal.y);
	if (normalY < minGroundNormalY)
		normalY = SurfaceNormalY(body, *landing.hit); //a round bottom on an edge reads as a steep slope

	if (normalY >= minGroundNormalY)
	{
		grounded = true;
		velocityY = 0.f;
		return result;
	}

	//Too steep to stand on: slide down it with what is left of the drop.
	grounded = false;
	const float fallen = std::max(0.f, before - landing.y);
	const float left = std::max(0.f, drop - fallen);
	return CollideAndSlide(body, result, rotation, glm::vec3(0.f, -left, 0.f), true);
}
