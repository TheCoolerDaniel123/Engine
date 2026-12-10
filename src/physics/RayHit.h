#pragma once

#include <glm/glm.hpp>

class btCollisionObject;

//The nearest thing a ray touched.
struct RayHit
{
	float fraction = 1.f; //0..1 along the ray
	glm::vec3 point{ 0.f }; //world space
	glm::vec3 normal{ 0.f }; //of the surface, world space; its sign is not guaranteed
	const btCollisionObject* body = nullptr; //what was hit
};
