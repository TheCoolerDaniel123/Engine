#include "objects/AnimatedObject.h"

#include <stdexcept>
#include <utility>

namespace
{
	const BoneMap& RequireBones(const SceneObject::Visual& visual)
	{
		if (!visual.model)
			throw std::invalid_argument("AnimatedObject: no model");
		if (!visual.model->IsAnimated())
			throw std::invalid_argument("AnimatedObject: the model has no skeleton");
		return visual.model->Bones();
	}
}

AnimatedObject::AnimatedObject(PhysicsWorld& world, Desc desc, std::shared_ptr<const Animation> animation, bool loop):
	SceneObject(world, std::move(desc)), animator(RequireBones(GetVisual()))
{
	if (!animation)
		throw std::invalid_argument("AnimatedObject: no animation");
	animator.Play(std::move(animation), loop);
}

void AnimatedObject::Update(float dt)
{
	animator.Update(dt);
}

void AnimatedObject::UploadPose(const ShaderProgram& shader) const
{
	animator.Upload(shader);
}