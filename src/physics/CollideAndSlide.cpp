#include "physics/CollideAndSlide.h"

#include <algorithm>

#include "physics/RigidBody.h"

namespace
{
	constexpr float kSkin = 0.02f; //the gap kept between the body and the surface it slides along
	constexpr int kMaxSlides = 3; //a corner needs two, the third is for safety
	constexpr float kMinMotion = 1e-5f;
}

glm::vec3 CollideAndSlide(const RigidBody& body, const glm::vec3& position, const glm::quat& rotation, const glm::vec3& motion, bool keepVertical)
{
	glm::vec3 result = position;
	glm::vec3 remaining = keepVertical ? motion : glm::vec3(motion.x, 0.f, motion.z);

	const glm::vec3 lift = keepVertical ? glm::vec3(0.f) : glm::vec3(0.f, kSkin, 0.f);

	for (int i = 0; i < kMaxSlides; ++i)
	{
		const float length = glm::length(remaining);
		if (length < kMinMotion)
			break;
		const glm::vec3 direction = remaining / length;

		const auto hit = body.Sweep(result + lift, rotation, remaining);
		if (!hit)
		{
			result += remaining;
			break;
		}

		//Up to the surface, minus the gap.
		const float travelled = std::max(0.f, hit->fraction * length - kSkin);
		result += direction * travelled;

		glm::vec3 normal = hit->normal;
		if (!keepVertical) normal.y = 0.f;

		if (glm::dot(normal, normal) < 1e-6f)
		{
			result += direction * (length - travelled); //a floor or a ceiling edge: nothing to slide along
			break;
		}
		normal = glm::normalize(normal);
		if (glm::dot(normal, direction) > 0.f)
			normal = -normal; //the sign is not guaranteed, the normal must oppose the motion

		//What is left of the motion after the contact, without the part that points into the surface.
		remaining *= 1.f - hit->fraction;
		remaining -= normal * glm::dot(remaining, normal);
	}

	return result;
}