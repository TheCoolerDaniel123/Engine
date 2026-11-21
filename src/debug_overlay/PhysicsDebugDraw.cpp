#include "PhysicsDebugDraw.h"

#include <glm/glm.hpp>

#include "core/Log.h"
#include "debug_overlay/DebugDraw.h"
#include "physics/PhysicsWorld.h"
#include "physics/BulletConverter.h"

void PhysicsDebugDraw::Draw(PhysicsWorld& world, Detail detail)
{
	int mode = DBG_DrawWireframe;
	if (detail == Detail::Everything) mode |= DBG_DrawAabb | DBG_DrawContactPoints;
	setDebugMode(mode);

	btDiscreteDynamicsWorld& native = world.Native();
	native.setDebugDrawer(this);
	native.debugDrawWorld();
	native.setDebugDrawer(nullptr);
}

void PhysicsDebugDraw::drawLine(const btVector3& from, const btVector3& to, const btVector3& color)
{
	out.Line(ToGlm(from), ToGlm(to), ToGlm(color));
}

void PhysicsDebugDraw::drawContactPoint(
	const btVector3& point, const btVector3& normal,
	btScalar, int,
	const btVector3& color)
{
	//A short stick along the contact normal: the length means nothing, only the direction does
	const glm::vec3 p = ToGlm(point);
	out.Line(p, p + ToGlm(normal) * 0.2f, ToGlm(color));
}

void PhysicsDebugDraw::reportErrorWarning(const char* message)
{
	Log::Message(message, Log::LOG_WARNING);
}