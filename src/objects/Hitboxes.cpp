#include "objects/Hitboxes.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

#include <glm/gtc/constants.hpp>
#include <glm/gtc/quaternion.hpp>

#include "graphics/model/Model.h"
#include "physics/CollisionGroups.h"

namespace
{
	constexpr int kHitboxTag = 0x4842; //marks bodies whose user pointer is a Hitboxes::Info*; SceneObject uses another

	//The shortest rotation that takes the unit vector `from` to the unit vector `to`.
	glm::quat ArcRotation(const glm::vec3& from, const glm::vec3& to)
	{
		const float d = glm::dot(from, to);
		if (d < -0.9999f)
		{
			//Opposite directions: any perpendicular axis will do.
			const glm::vec3 helper = std::abs(from.x) < 0.9f ? glm::vec3(1.f, 0.f, 0.f) : glm::vec3(0.f, 1.f, 0.f);
			return glm::angleAxis(glm::pi<float>(), glm::normalize(glm::cross(from, helper)));
		}

		const glm::vec3 c = glm::cross(from, to);
		return glm::normalize(glm::quat(1.f + d, c.x, c.y, c.z));
	}
}

Hitboxes::Hitboxes(AnimatedObject& owner, PhysicsWorld& world, const Model& model, float scale, const Config& config,
	const std::vector<glm::mat4>& finalMatrices, const glm::mat4& modelMatrix)
{
	if (!model.IsSkinned())
		throw std::invalid_argument("Hitboxes: the model has no skeleton");
	if (model.Bounds().IsEmpty())
		throw std::invalid_argument("Hitboxes: the model has no geometry");

	using Bone = BoneMap::value_type;
	const BoneMap& bones = model.Bones();

	std::vector<const Bone*> byId(bones.size(), nullptr);
	for (const Bone& bone : bones)
		if (bone.second.id >= 0 && static_cast<std::size_t>(bone.second.id) < byId.size())
			byId[bone.second.id] = &bone;

	const float minLength = config.minLengthRatio * model.Bounds().Size().y;
	const float radiusRatio = std::min(config.radiusRatio, 0.5f);

	//Rays always see a hitbox; dynamic bodies (group Default) only if asked to.
	const int mask = config.collideWithDynamic
		? (CollisionGroup::Query | btBroadphaseProxy::DefaultFilter)
		: CollisionGroup::Query;

	for (const Bone* bone : byId)
	{
		if (!bone)
			continue;

		//The capsule runs from the bone to its longest child.
		const Bone* end = nullptr;
		float endLength = 0.f;
		for (const Bone* child : byId)
		{
			if (!child || child->second.parent != bone->second.id)
				continue;

			const float length = glm::distance(child->second.bindPosition, bone->second.bindPosition);
			if (length > endLength)
			{
				end = child;
				endLength = length;
			}
		}
		if (!end || endLength < minLength)
			continue;

		const float length = endLength * scale;
		const float radius = radiusRatio * length;

		auto entry = std::make_unique<Entry>();
		entry->info = { &owner, bone->first };
		entry->bone = bone->second.id;
		entry->end = end->second.id;
		entry->boneJoint = glm::inverse(bone->second.offset)[3];
		entry->endJoint = glm::inverse(end->second.offset)[3];
		entry->body = std::make_unique<RigidBody>(world,
			RigidBody::Desc{
				.shape = CollisionShape::Capsule(radius, length - 2.f * radius),
				.type = BodyType::Kinematic,
				.group = CollisionGroup::Hitbox,
				.mask = mask },
				glm::vec3(0.f), glm::quat(1.f, 0.f, 0.f, 0.f));
		entry->body->Native().setUserPointer(&entry->info);
		entry->body->Native().setUserIndex(kHitboxTag);

		Place(*entry, finalMatrices, modelMatrix, true);
		entries.push_back(std::move(entry));
	}

	if (entries.empty())
		throw std::invalid_argument("Hitboxes: no bone is long enough for a hitbox");
}

void Hitboxes::Update(const std::vector<glm::mat4>& finalMatrices, const glm::mat4& modelMatrix, bool teleport)
{
	for (const auto& entry : entries)
		Place(*entry, finalMatrices, modelMatrix, teleport);
}

const Hitboxes::Info* Hitboxes::FromBody(const btCollisionObject* collisionObject)
{
	if (!collisionObject || collisionObject->getUserIndex() != kHitboxTag)
		return nullptr;
	return static_cast<const Info*>(collisionObject->getUserPointer());
}

void Hitboxes::Place(Entry& entry, const std::vector<glm::mat4>& finalMatrices, const glm::mat4& modelMatrix, bool teleport)
{
	//The joint of a bone is its origin moved by the bone's skinning matrix.
	const glm::vec3 a = glm::vec3(modelMatrix * (finalMatrices[entry.bone] * entry.boneJoint));
	const glm::vec3 b = glm::vec3(modelMatrix * (finalMatrices[entry.end] * entry.endJoint));

	const glm::vec3 axis = b - a;
	const float length = glm::length(axis);
	const glm::vec3 center = 0.5f * (a + b);
	const glm::quat rotation = length > 1e-6f ? ArcRotation(glm::vec3(0.f, 1.f, 0.f), axis / length) : entry.body->Rotation();

	if (teleport)
		entry.body->SetTransform(center, rotation);
	else
		entry.body->MoveKinematic(center, rotation);
}