#pragma once

#include <btBulletDynamicsCommon.h>

class DebugDraw;
class PhysicsWorld;

//Adapter: Bullet describes colliders as lines, DebugDraw batches them.
//The drawer is attached to the world only while Draw() runs, so the world never keeps a dangling pointer.
class PhysicsDebugDraw final : public btIDebugDraw
{
	public:
		enum class Detail
		{
			Shapes, //collider wireframes
			Everything //also bounding boxes and contact points
		};

		explicit PhysicsDebugDraw(DebugDraw& target): out(target) {}

		//Call after PhysicsWorld::Step, then flush the DebugDraw batch.
		void Draw(PhysicsWorld& world, Detail detail);

		//btIDebugDraw
		void drawLine(const btVector3& from, const btVector3& to, const btVector3& color) override;
		void drawContactPoint(
			const btVector3& point, const btVector3& normal, btScalar distance,
			int lifeTime, const btVector3& color) override;
		void reportErrorWarning(const char* message) override;
		void draw3dText(const btVector3&, const char*) override {} //no text rendering yet
		void setDebugMode(int mode) override { debugMode = mode; }
		int getDebugMode() const override { return debugMode; }

	private:
		DebugDraw& out;
		int debugMode = DBG_NoDebug;
};