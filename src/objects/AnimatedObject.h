#pragma once

#include <cstdint>
#include <memory>
#include <random>
#include <string_view>

#include "animation/AnimationSet.h"
#include "animation/AnimationStateMachine.h"
#include "animation/Animator.h"
#include "objects/SceneObject.h"
#include "objects/Locomotion.h"
#include "objects/Hitboxes.h"
#include "controllers/IController.h"

//A SceneObject whose model is skinned and played by an Animator.
//An AnimationStateMachine over a shared AnimationSet decides which clip plays
//The clip's settings may also move and turn the object (see ClipSettings)
//A body must be kinematic if any clip moves or turns the object
class AnimatedObject : public SceneObject
{
	public:
		//Throws std::invalid_argument: no model, a model without a skeleton, or no animation
		//Throws std::invalid_argument: any clip that does not fit the model's skeleton
		//Throws std::invalid_argument: any clip has movement, and body type is not kinematic
		//Throws std::length_error (from Animator) if the skeleton has more than kMaxBones bones
		AnimatedObject(PhysicsWorld& world, Desc desc, std::shared_ptr<const AnimationSet> clips, std::uint32_t seed = std::random_device{}());

		void Update(float dt) override; //Controller, ground state, state machine, then the clip's motion (see Locomotion), then the animation

		bool Request(std::string_view name, bool force = false) { return machine.Request(name, force); }
		void RequestIdle() { machine.RequestIdle(); }

		const AnimationStateMachine& GetStateMachine() const { return machine; }
		const Animator& GetAnimator() const { return animator; }

		//The controller acts first in Update. Calls IController::OnAttach, which may throw (the old controller stays).
		//Null: the object only plays its idle rotation.
		void SetController(std::unique_ptr<IController> newController);

		//Gives the object gravity, ground following and stepping onto ledges (see KinematicMotor).
		void SetMotor(const KinematicMotor::Config& config) { locomotion.SetMotor(config); }

		//Turns around OY. Applied in the next Update together with the clip's turning, pose written once per frame
		void Turn(float degrees) { locomotion.Turn(degrees); }

		void Teleport(const glm::vec3& position, const glm::quat& rotation) override;

		//Adds bone hitboxes that follow the animation. The model must be drawn with a uniform scale;
		void EnableHitboxes(PhysicsWorld& world, const Hitboxes::Config& config = {});

		void SetIdleOrder(AnimationStateMachine::IdleOrder order) { machine.SetIdleOrder(order); }

	protected:
		//Uploads has_skin = true and the bone matrices, in the main pass and in the shadow passes
		void UploadPose(const ShaderProgram& shader) const override;

	private:
		AnimationStateMachine machine;
		Animator animator;

		std::unique_ptr<IController> controller;

		Locomotion locomotion;

		std::unique_ptr<Hitboxes> hitboxes;
		bool hitboxesJumped = false; //the pose was teleported since the last Update
};