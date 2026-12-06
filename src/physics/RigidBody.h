#pragma once

#include <memory>
#include <optional>

#include <btBulletDynamicsCommon.h>
#include <optional>

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

#include "physics/CollisionShape.h"

class PhysicsWorld;

enum class BodyType
{
	Static, //never moves
	Dynamic, //driven by the simulation
	Kinematic //driven by the engine through MoveKinematic, pushes dynamic bodies
};

//One body in a PhysicsWorld. The world must outlive it. Removes itself from the world on destruction.
class RigidBody
{
	public:
		struct Desc
		{
			std::shared_ptr<CollisionShape> shape;
			BodyType type = BodyType::Static;
			float mass = 1.f; //Dynamic only
			float friction = 0.5f;
			float restitution = 0.f;
			std::optional<int> group; //what this body is
			std::optional<int> mask; //what it collides with; with both unset Bullet picks filters by body type
		};

		struct SweepHit
		{
			float fraction = 1.f; //0..1: how far along the motion the shape got before touching something
			glm::vec3 normal{ 0.f }; //of the contact, in world space; its sign is not guaranteed
			glm::vec3 point{ 0.f }; //where it touches, in world space
		};

		struct RayHit
		{
			float fraction = 1.f; //0..1 along the ray
			glm::vec3 point{ 0.f };
			glm::vec3 normal{ 0.f }; //of the surface, in world space; its sign is not guaranteed
		};

		//Throws std::invalid_argument: no shape, Dynamic with mass <= 0, or Dynamic with a concave shape.
		RigidBody(PhysicsWorld& world, const Desc& desc, const glm::vec3& position = glm::vec3(0.f), const glm::quat& rotation = glm::quat(1.f, 0.f, 0.f, 0.f));
		~RigidBody();

		RigidBody(RigidBody&&) noexcept = default;
		RigidBody& operator=(RigidBody&&) = delete;
		RigidBody(const RigidBody&) = delete;
		RigidBody& operator=(const RigidBody&) = delete;

		BodyType Type() const { return type; }

		//Interpolated pose, ready for rendering (no scale).
		glm::mat4 Matrix() const;
		glm::vec3 Position() const;
		glm::quat Rotation() const;

		//Teleport, any body type. Resets velocities and the interpolation history,
		//so a kinematic body does not push anything on the way.
		void SetTransform(const glm::vec3& position, const glm::quat& rotation);

		//Kinematic only (throws std::logic_error otherwise). Call once per frame, before PhysicsWorld::Step.
		//Bullet derives the body's velocity from the pose change, so it pushes dynamic bodies.
		void MoveKinematic(const glm::vec3& position, const glm::quat& rotation);

		void ApplyImpulse(const glm::vec3& impulse);
		glm::vec3 LinearVelocity() const;
		void SetLinearVelocity(const glm::vec3& velocity);

		std::optional<RigidBody::SweepHit> Sweep(
			const glm::vec3& position, const glm::quat& rotation, const glm::vec3& motion,
			int mask = btBroadphaseProxy::StaticFilter) const;
		std::optional<RayHit> RayCast(
			const glm::vec3& from, const glm::vec3& to,
			int mask = btBroadphaseProxy::StaticFilter) const;

		btRigidBody& Native() { return *body; } //wrap in the future

	private:
		btTransform Pose() const;

		//Destruction runs bottom-up: body first, then what it points to.
		PhysicsWorld* world;
		BodyType type;
		std::shared_ptr<CollisionShape> shape;
		std::unique_ptr<btDefaultMotionState> motion;
		std::unique_ptr<btRigidBody> body;
};
