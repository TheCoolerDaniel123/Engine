#pragma once

#include <memory>

#include "animation/Animation.h"
#include "animation/Animator.h"
#include "objects/SceneObject.h"

//A SceneObject whose model is skinned and played by an Animator. Works with or without a body
class AnimatedObject : public SceneObject
{
	public:
		//Throws std::invalid_argument: no model, a model without a skeleton, or no animation
		//Throws std::length_error (from Animator) if the skeleton has more than kMaxBones bones
		AnimatedObject(PhysicsWorld& world, Desc desc, std::shared_ptr<const Animation> animation, bool loop = true);

		void Update(float dt) override; //Advances the animation. Pass the scaled delta, so pause works

		Animator& GetAnimator() { return animator; }
		const Animator& GetAnimator() const { return animator; }

	protected:
		//Uploads has_anim = true and the bone matrices, in the main pass and in the shadow passes
		void UploadPose(const ShaderProgram& shader) const override;

	private:
		Animator animator;
};