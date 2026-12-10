#include "physics/PhysicsWorld.h"

#include "physics/BulletConverter.h"

PhysicsWorld::PhysicsWorld():
	config(std::make_unique<btDefaultCollisionConfiguration>()),
	dispatcher(std::make_unique<btCollisionDispatcher>(config.get())),
	broadphase(std::make_unique<btDbvtBroadphase>()),
	solver(std::make_unique<btSequentialImpulseConstraintSolver>()),
	world(std::make_unique<btDiscreteDynamicsWorld>(dispatcher.get(), broadphase.get(), solver.get(), config.get()))
{
	SetGravity({ 0.f, -9.81f, 0.f });
}

void PhysicsWorld::Step(float dt)
{
	world->stepSimulation(dt, kMaxSubSteps, kFixedStep);
}

void PhysicsWorld::SetGravity(const glm::vec3& gravity)
{
	world->setGravity(ToBt(gravity));
}

std::optional<RayHit> PhysicsWorld::RayCast(const glm::vec3& from, const glm::vec3& to, int mask) const
{
	btCollisionWorld::ClosestRayResultCallback callback(ToBt(from), ToBt(to));
	callback.m_collisionFilterGroup = CollisionGroup::Query;
	callback.m_collisionFilterMask = mask;
	world->rayTest(ToBt(from), ToBt(to), callback);

	if (!callback.hasHit())
		return std::nullopt;
	return RayHit{ callback.m_closestHitFraction, ToGlm(callback.m_hitPointWorld), ToGlm(callback.m_hitNormalWorld),
		callback.m_collisionObject };
}