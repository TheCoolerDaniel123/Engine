#pragma once

#include <memory>
#include <optional>

#include <btBulletDynamicsCommon.h>

#include <glm/vec3.hpp>

#include "RayHit.h"
#include "CollisionGroups.h"

//Owns the Bullet world. Declare it in Scene before everything that holds RigidBody objects.
class PhysicsWorld
{
	public:
		PhysicsWorld();

		PhysicsWorld(const PhysicsWorld&) = delete;
		PhysicsWorld& operator=(const PhysicsWorld&) = delete;

		//dt in seconds. Pass the scaled delta. Bullet runs as many fixed steps as fit
		//and interpolates the poses read through the motion states.
		void Step(float dt);

		void SetGravity(const glm::vec3& gravity);

		//The nearest hit along the segment. `mask` picks the groups that count; the ray belongs to CollisionGroup::Query
		std::optional<RayHit> RayCast(
			const glm::vec3& from, const glm::vec3& to,
			int mask = btBroadphaseProxy::AllFilter) const;

		btDiscreteDynamicsWorld& Native() { return *world; }

		static constexpr float kFixedStep = 1.f / 60.f;
		static constexpr int kMaxSubSteps = 8;

	private:
		//Destruction runs bottom-up, so the world must be declared last.
		std::unique_ptr<btDefaultCollisionConfiguration> config;
		std::unique_ptr<btCollisionDispatcher> dispatcher;
		std::unique_ptr<btDbvtBroadphase> broadphase;
		std::unique_ptr<btSequentialImpulseConstraintSolver> solver;
		std::unique_ptr<btDiscreteDynamicsWorld> world;
};