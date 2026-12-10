#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include <glm/glm.hpp>

#include "physics/RigidBody.h"

class AnimatedObject;
class Model;
class PhysicsWorld;

//Capsules along the bones of a skinned model. They follow the animation and exist for queries only (rays):
//they collide with nothing, so they neither block nor push. The movement collider of the object is its own body.
class Hitboxes
{
	public:
		struct Config
		{
			float minLengthRatio = 0.05f; //bones shorter than this part of the model's height get none (fingers, toes)
			float radiusRatio = 0.25f; //radius as a part of the bone's length, up to 0.5
			bool collideWithDynamic = true; //limbs push dynamic bodies and bodies bounce off them; false: queries only
		};

		//What a hit body belongs to.
		struct Info
		{
			AnimatedObject* owner = nullptr;
			std::string bone;
		};

		//The model must be skinned and drawn with a uniform scale;
		//Throws std::invalid_argument otherwise, or if no bone is long enough. 
		//The hitboxes are placed at the pose given by `finalMatrices` and `modelMatrix` 
		Hitboxes(AnimatedObject& owner, PhysicsWorld& world, const Model& model, float scale, const Config& config,
			const std::vector<glm::mat4>& finalMatrices, const glm::mat4& modelMatrix);

		//After the animation and the pose updated. `teleport`: the object jumped, so the hitboxes jump with it instead of sweeping
		void Update(const std::vector<glm::mat4>& finalMatrices, const glm::mat4& modelMatrix, bool teleport = false);

		std::size_t Size() const { return entries.size(); }

		//Null if the body is not a hitbox.
		static const Hitboxes::Info* FromBody(const btCollisionObject* collisionObject);

	private:
		struct Entry
		{
			Hitboxes::Info info; //the body's user pointer leads here: the entry must not move
			int bone = 0;
			int end = 0; //the child bone the capsule points to
			glm::vec4 boneJoint{ 0.f }; //the bones' origins in the bind pose, in the space of the mesh
			glm::vec4 endJoint{ 0.f };
			std::unique_ptr<RigidBody> body;
		};

		static void Place(Entry& entry, const std::vector<glm::mat4>& finalMatrices, const glm::mat4& modelMatrix, bool teleport);

		std::vector<std::unique_ptr<Entry>> entries;
};
