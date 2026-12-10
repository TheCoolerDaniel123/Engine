#include "physics/RigidBody.h"

#include <stdexcept>

#include <glm/gtc/type_ptr.hpp>

#include "physics/BulletConverter.h"
#include "physics/PhysicsWorld.h"

namespace
{
	struct SweepCallback : btCollisionWorld::ClosestConvexResultCallback
	{
		SweepCallback(const btVector3& from, const btVector3& to, const btCollisionObject* me, int mask):
			ClosestConvexResultCallback(from, to), self(me) { m_collisionFilterMask = mask; }

		bool needsCollision(btBroadphaseProxy* proxy) const override
		{
			if (proxy->m_clientObject == static_cast<const void*>(self))
				return false; 
			return ClosestConvexResultCallback::needsCollision(proxy);
		}

		const btCollisionObject* self;
	};

	struct RayCallback : btCollisionWorld::ClosestRayResultCallback
	{
		RayCallback(const btVector3& from, const btVector3& to, const btCollisionObject* me, int mask):
			ClosestRayResultCallback(from, to), self(me) { m_collisionFilterMask = mask; }

		bool needsCollision(btBroadphaseProxy* proxy) const override
		{
			if (proxy->m_clientObject == static_cast<const void*>(self))
				return false; //the body does not hit itself
			return ClosestRayResultCallback::needsCollision(proxy);
		}

		const btCollisionObject* self;
	};
}

RigidBody::RigidBody(PhysicsWorld& w, const Desc& desc, const glm::vec3& position, const glm::quat& rotation):
	world(&w), type(desc.type), shape(desc.shape)
{
	if (!shape) throw std::invalid_argument("RigidBody: no collision shape");

	const bool dynamic = type == BodyType::Dynamic;
	if (dynamic && desc.mass <= 0.f) throw std::invalid_argument("RigidBody: dynamic body needs mass > 0");
	if (dynamic && shape->IsConcave()) throw std::invalid_argument("RigidBody: concave shape cannot be dynamic");

	const float mass = dynamic ? desc.mass : 0.f;
	btVector3 inertia(0, 0, 0);
	if (dynamic) shape->Native().calculateLocalInertia(mass, inertia);

	motion = std::make_unique<btDefaultMotionState>(btTransform(ToBt(rotation), ToBt(position)));

	btRigidBody::btRigidBodyConstructionInfo info(mass, motion.get(), &shape->Native(), inertia);
	info.m_friction = desc.friction;
	info.m_restitution = desc.restitution;
	body = std::make_unique<btRigidBody>(info);

	if (type == BodyType::Kinematic)
	{
		body->setCollisionFlags(body->getCollisionFlags() | btCollisionObject::CF_KINEMATIC_OBJECT);
		body->setActivationState(DISABLE_DEACTIVATION); //a sleeping kinematic body would stop pushing others
	}

	if (desc.group || desc.mask)
	{
		world->Native().addRigidBody(body.get(),
			desc.group.value_or(btBroadphaseProxy::DefaultFilter),
			desc.mask.value_or(btBroadphaseProxy::AllFilter));
	}
	else
	{
		world->Native().addRigidBody(body.get()); //Bullet's own filters for static, kinematic and dynamic bodies
	}
}

RigidBody::~RigidBody()
{
	if (body) world->Native().removeRigidBody(body.get()); //null after move
}

btTransform RigidBody::Pose() const
{
	btTransform t;
	motion->getWorldTransform(t); //interpolated by stepSimulation (dynamic) or written by us (kinematic)
	return t;
}

glm::mat4 RigidBody::Matrix() const
{
	glm::mat4 m;
	Pose().getOpenGLMatrix(glm::value_ptr(m));
	return m;
}

glm::vec3 RigidBody::Position() const { return ToGlm(Pose().getOrigin()); }
glm::quat RigidBody::Rotation() const { return ToGlm(Pose().getRotation()); }

void RigidBody::SetTransform(const glm::vec3& position, const glm::quat& rotation)
{
	const btTransform t(ToBt(rotation), ToBt(position));
	body->setCenterOfMassTransform(t); //also resets the interpolation transform: no streak, no pushing
	motion->setWorldTransform(t);
	body->setLinearVelocity({ 0, 0, 0 });
	body->setAngularVelocity({ 0, 0, 0 });
	body->clearForces();
	body->activate();
}

void RigidBody::MoveKinematic(const glm::vec3& position, const glm::quat& rotation)
{
	if (type != BodyType::Kinematic) throw std::logic_error("RigidBody::MoveKinematic: body is not kinematic");

	//Only the motion state: stepSimulation reads it, compares with the previous pose and sets the velocity.
	motion->setWorldTransform(btTransform(ToBt(rotation), ToBt(position)));
}

void RigidBody::ApplyImpulse(const glm::vec3& impulse)
{
	body->activate();
	body->applyCentralImpulse(ToBt(impulse));
}

glm::vec3 RigidBody::LinearVelocity() const { return ToGlm(body->getLinearVelocity()); }

void RigidBody::SetLinearVelocity(const glm::vec3& velocity)
{
	body->activate();
	body->setLinearVelocity(ToBt(velocity));
}

std::optional<RigidBody::SweepHit> RigidBody::Sweep(
	const glm::vec3& position, const glm::quat& rotation,
	const glm::vec3& motion, int mask) const
{
	btCollisionShape* collisionShape = body->getCollisionShape();
	const btTransform start(ToBt(rotation), ToBt(position));
	const btVector3 delta = ToBt(motion);

	std::optional<RigidBody::SweepHit> nearest;
	const auto sweep = [&](const btConvexShape& convex, const btTransform& from)
		{
			const btTransform to(from.getBasis(), from.getOrigin() + delta);
			SweepCallback callback(from.getOrigin(), to.getOrigin(), body.get(), mask);
			world->Native().convexSweepTest(&convex, from, to, callback);

			if (callback.hasHit() && (!nearest || callback.m_closestHitFraction < nearest->fraction))
				nearest = SweepHit{ callback.m_closestHitFraction, ToGlm(callback.m_hitNormalWorld), ToGlm(callback.m_hitPointWorld) };
		};

	if (collisionShape->isConvex())
		sweep(static_cast<const btConvexShape&>(*collisionShape), start);
	else if (collisionShape->isCompound())
	{
		const auto& compound = static_cast<const btCompoundShape&>(*collisionShape);
		for (int i = 0; i < compound.getNumChildShapes(); ++i)
			if (compound.getChildShape(i)->isConvex())
				sweep(static_cast<const btConvexShape&>(*compound.getChildShape(i)), start * compound.getChildTransform(i));
	}

	return nearest;
}

std::optional<RayHit> RigidBody::RayCast(const glm::vec3& from, const glm::vec3& to, int mask) const
{
	RayCallback callback(ToBt(from), ToBt(to), body.get(), mask);
	world->Native().rayTest(ToBt(from), ToBt(to), callback);

	if (!callback.hasHit())
		return std::nullopt;
	return RayHit{ callback.m_closestHitFraction, ToGlm(callback.m_hitPointWorld), ToGlm(callback.m_hitNormalWorld), callback.m_collisionObject };
}