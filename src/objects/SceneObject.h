#pragma once

#include <memory>
#include <optional>

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

#include "physics/RigidBody.h"

class PhysicsWorld;
class Model;
class ShaderProgram;

//A pose plus an optional rigid body plus an optional model. The parts are independent:
//body + model: a physical object;  body only: an invisible collider
//model only: decoration; neither: just a point with a pose
//Not movable: the body keeps a pointer to this object (see FromBody), so keep it in a unique_ptr
//The world must outlive the object
class SceneObject
{
	public:
		//How the model sits on the pose. Offset and rotation are in the object's frame
		struct Visual
		{
			std::shared_ptr<const Model> model; //null: invisible
			glm::vec3 offset{ 0.f };
			glm::quat rotation{ 1.f, 0.f, 0.f, 0.f };
			glm::vec3 scale{ 1.f };
			bool castsShadow = true;
		};

		struct Desc
		{
			glm::vec3 position{ 0.f };
			glm::quat rotation{ 1.f, 0.f, 0.f, 0.f };
			std::optional<RigidBody::Desc> body; //the body starts at the object's pose
			Visual visual;
		};

		SceneObject(PhysicsWorld& world, Desc desc);
		virtual ~SceneObject() = default;

		SceneObject(const SceneObject&) = delete;
		SceneObject& operator=(const SceneObject&) = delete;
		SceneObject(SceneObject&&) = delete;
		SceneObject& operator=(SceneObject&&) = delete;

		
		virtual void Update(float dt) {} //before the physics step

		void Draw(const ShaderProgram& shader) const; //materials and geometry
		void DrawGeometry(const ShaderProgram& shader) const; //geometry only: depth passes and debug views
		bool CastsShadow() const { return visual.model && visual.castsShadow; }

		//Pose: from the body if there is one, otherwise the object's own
		glm::vec3 Position() const;
		glm::quat Rotation() const;
		glm::mat4 PoseMatrix() const;

		glm::mat4 ModelMatrix() const; //Pose * visual offset, rotation and scale

		void Teleport(const glm::vec3& position, const glm::quat& rotation);

		//Per-frame movement driven by code. A kinematic body keeps pushing dynamic ones; without a body
		//the pose is simply set. Throws std::logic_error; for a Static or Dynamic body use Teleport
		void Move(const glm::vec3& position, const glm::quat& rotation);

		RigidBody* Body() { return body ? &*body : nullptr; } //null if there is no body
		const RigidBody* Body() const { return body ? &*body : nullptr; }
		const Visual& GetVisual() const { return visual; }

		//For raycasts and contacts. Null if the body does not belong to a SceneObject
		static SceneObject* FromBody(const btCollisionObject* collisionObject)
		{
			if (!collisionObject || collisionObject->getUserIndex() != kSceneObjectTag) return nullptr;
			return static_cast<SceneObject*>(collisionObject->getUserPointer());
		}

		//If there is one, the follow camera takes its yaw from here.
		float HeadingDegrees() const;

	protected:
		//Called by Draw and DrawShadow with the shader in use. Default: has_anim = false
		//Animated objects override it to upload has_anim = true and the bone matrices
		virtual void UploadPose(const ShaderProgram& shader) const;

	private:
		//Only used while there is no body
		glm::vec3 position;
		glm::quat rotation;

		std::optional<RigidBody> body;
		Visual visual;

		static constexpr int kSceneObjectTag = 0x534F424A; //marks bodies whose user pointer is a SceneObject*
};