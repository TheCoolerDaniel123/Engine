#pragma once

#include <cstdint>
#include <memory>
#include <random>
#include <string_view>

#include "animation/AnimationSet.h"
#include "animation/AnimationStateMachine.h"
#include "animation/Animator.h"
#include "objects/SceneObject.h"

//A SceneObject whose model is skinned and played by an Animator.
//An AnimationStateMachine over a shared AnimationSet decides which clip plays
//The clip's settings may also move and turn the object (see ClipSettings)
//A body must be kinematic if any clip moves or turns the object
class AnimatedObject : public SceneObject
{
	public:
		//Throws std::invalid_argument: no model, a model without a skeleton, or no animation
		//Throws std::invalid_argument: any clip that does not fit the model's skeleton
		//Throws std::length_error (from Animator) if the skeleton has more than kMaxBones bones
		AnimatedObject(PhysicsWorld& world, Desc desc, std::shared_ptr<const AnimationSet> clips, std::uint32_t seed = std::random_device{}());

		void Update(float dt) override; //State machine, then the clip's motion, then the animation. Pass the scaled delta

		bool Request(std::string_view name, bool force = false) { return machine.Request(name, force); }

		AnimationStateMachine& GetStateMachine() { return machine; }
		const AnimationStateMachine& GetStateMachine() const { return machine; }
		Animator& GetAnimator() { return animator; }
		const Animator& GetAnimator() const { return animator; }

	protected:
		//Uploads has_anim = true and the bone matrices, in the main pass and in the shadow passes
		void UploadPose(const ShaderProgram& shader) const override;

	private:
		void ApplyClipMotion(float dt);

		AnimationStateMachine machine;
		Animator animator;
};