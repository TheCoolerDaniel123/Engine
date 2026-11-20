#pragma once

#include <cstdint>
#include <memory>
#include <span>
#include <vector>

#include <btBulletDynamicsCommon.h>

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

//Owns a Bullet shape and everything it does not own itself (triangle data, children of a compound).
//Sizes are final: there is no setLocalScaling, so one instance can be shared between bodies.
class CollisionShape
{
	public:
		struct Child
		{
			std::shared_ptr<CollisionShape> shape;
			glm::vec3 position{ 0.f };
			glm::quat rotation{ 1.f, 0.f, 0.f, 0.f };
		};

		static std::shared_ptr<CollisionShape> Box(const glm::vec3& halfExtents);
		static std::shared_ptr<CollisionShape> Sphere(float radius);
		static std::shared_ptr<CollisionShape> Capsule(float radius, float cylinderHeight); //Y axis
		static std::shared_ptr<CollisionShape> Cylinder(const glm::vec3& halfExtents); //Y axis
		static std::shared_ptr<CollisionShape> StaticPlane(const glm::vec3& normal, float constant);
		static std::shared_ptr<CollisionShape> Compound(std::vector<Child> children);

		//Concave: static and kinematic bodies only. `scale` is applied to the vertices by Bullet,
		//so do not share an instance between bodies of different scale.
		static std::shared_ptr<CollisionShape> TriangleMesh(
			std::span<const glm::vec3> positions,
			std::span<const std::uint32_t> indices,
			const glm::vec3& scale = glm::vec3(1.f));

		CollisionShape(const CollisionShape&) = delete;
		CollisionShape& operator=(const CollisionShape&) = delete;

		btCollisionShape& Native() { return *shape; }
		bool IsConcave() const { return shape->isConcave(); }

	private:
		explicit CollisionShape(std::unique_ptr<btCollisionShape> s) : shape(std::move(s)) {}

		//Destruction runs bottom-up: the shape dies first, then what it points to.
		std::unique_ptr<btTriangleMesh> mesh;
		std::vector<std::shared_ptr<CollisionShape>> keepAlive;
		std::unique_ptr<btCollisionShape> shape;
};