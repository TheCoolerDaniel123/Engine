#pragma once

#include <limits>

#include <glm/glm.hpp>

//Axis-aligned bounding box. A default-constructed one is empty and grows with Extend.
struct Aabb
{
	glm::vec3 min{ std::numeric_limits<float>::max() };
	glm::vec3 max{ std::numeric_limits<float>::lowest() };

	bool IsEmpty() const { return min.x > max.x; }

	void Extend(const glm::vec3& point)
	{
		min = glm::min(min, point);
		max = glm::max(max, point);
	}

	void Extend(const Aabb& other)
	{
		if (other.IsEmpty()) return;
		Extend(other.min);
		Extend(other.max);
	}

	glm::vec3 Size() const { return IsEmpty() ? glm::vec3(0.f) : max - min; }
	glm::vec3 Center() const { return IsEmpty() ? glm::vec3(0.f) : (min + max) * 0.5f; }
};