#include "physics/RigidBody.h"

#include <stdexcept>

#include <glm/gtc/type_ptr.hpp>

#include "physics/BulletConverter.h"
#include "physics/PhysicsWorld.h"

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
