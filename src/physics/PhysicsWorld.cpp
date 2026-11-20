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