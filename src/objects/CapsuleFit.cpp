#include "objects/CapsuleFit.h"

#include <algorithm>
#include <stdexcept>
#include <utility>
#include <vector>

CapsuleFit FitCapsule(
	const Aabb& bounds, const glm::quat& visualRotation, const glm::vec3& visualScale,
	std::optional<float> radius, std::optional<glm::vec2> center)
{
	if (bounds.IsEmpty())
		throw std::invalid_argument("FitCapsule: the model has no geometry");

	const glm::vec3 size = bounds.Size() * glm::abs(visualScale);
	const float height = size.y;
	if (height <= 0.f)
		throw std::invalid_argument("FitCapsule: the model has no height");

	float r = radius.value_or(0.5f * std::min(size.x, size.z));
	r = std::min(r, 0.5f * height); //a capsule cannot be shorter than its two caps
	if (r <= 0.f)
		throw std::invalid_argument("FitCapsule: the model has no width");

	CapsuleFit fit;
	fit.height = height;
	fit.radius = r;

	//A compound with one child: the capsule is lifted so that the body's origin stays at the feet
	std::vector<CollisionShape::Child> children;
	children.push_back({ CollisionShape::Capsule(r, height - 2.f * r), glm::vec3(0.f, 0.5f * height, 0.f) });
	fit.shape = CollisionShape::Compound(std::move(children));

	//The middle of the model's underside must end up in the object's origin
	const glm::vec2 axis = center.value_or(glm::vec2(0.f));
	const glm::vec3 underside(axis.x, bounds.min.y, axis.y);
	fit.visualOffset = -(visualRotation * (visualScale * underside));

	return fit;
}