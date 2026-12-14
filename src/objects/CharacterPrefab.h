#pragma once

#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

#include "animation/AnimationSet.h"
#include "animation/AnimationStateMachine.h"
#include "objects/CapsuleFit.h"
#include "objects/Hitboxes.h"
#include "physics/KinematicMotor.h"

class AnimatedObject;
class Model;
class ModelLibrary;
class PhysicsWorld;

//Everything that makes one kind of character: its model, clips and the numbers that tune its body.
//Paths are relative to the models root.
struct CharacterDef
{
	struct Clip
	{
		std::string name;
		std::filesystem::path file;
		ClipSettings settings;
		bool idle = false; //joins the idle rotation, in the order of the list
	};

	std::filesystem::path model;
	float scale = 1.f; //uniform
	float facingDegrees = 0.f; //turns the model to face the object's forward (-Z) when the object is not rotated
	float radiusRatio = 0.2f; //radius of the movement capsule / height: it follows the torso, limbs stick out
	float stepHeightRatio = 0.2f; //of the height; replaces motor.stepHeight
	KinematicMotor::Config motor;
	Hitboxes::Config hitboxes;
	std::vector<Clip> clips;
	std::optional<AnimationSet::AirClips> air;
	AnimationStateMachine::IdleOrder idleOrder = AnimationStateMachine::IdleOrder::Sequential;
};

//A character kind with its assets loaded: spawn as many instances as needed, they share the model,
//the clips and the shape of the movement capsule.
class CharacterPrefab
{
	public:
		//Loads the model and the clips and fits the capsule. Throws what loading and validation throw.
		CharacterPrefab(CharacterDef definition, ModelLibrary& models);

		//A new character with its feet at `position`. A kinematic body with a motor and hitboxes.
		//Throws std::invalid_argument if a clip does not fit the model's skeleton.
		std::unique_ptr<AnimatedObject> Spawn(PhysicsWorld& world, const glm::vec3& position,
			const glm::quat& rotation = glm::quat(1.f, 0.f, 0.f, 0.f)) const;

		float Height() const { return fit.height; } //world units

	private:
		CharacterDef def;
		std::shared_ptr<const Model> model;
		glm::quat facing;
		CapsuleFit fit;
		std::shared_ptr<const AnimationSet> clips;
};
