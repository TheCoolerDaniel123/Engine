#include "objects/AnimatedObject.h"

#include <stdexcept>
#include <utility>

#include <glm/gtc/quaternion.hpp>

#include "graphics/model/Model.h"
#include "physics/CollideAndSlide.h"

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

	void RequireCompatible(const AnimationSet& clips, const BoneMap& bones)
	{
		for (std::size_t i = 0; i < clips.Size(); ++i)
		{
			const AnimationSet::Clip& clip = clips.At(i);
			const std::vector<std::string> missing = clip.animation->MissingBones(bones);
			if (!missing.empty())
				throw std::invalid_argument(std::format(
					"AnimatedObject: clip '{}' does not fit the model: {} of {} bones are missing, e.g. '{}'",
					clip.name, missing.size(), bones.size(), missing.front()));
		}
	}

	void RequireKinematicIfMoving(const AnimationSet& clips, const RigidBody* body)
	{
		if (!body || body->Type() == BodyType::Kinematic)
			return;

		for (std::size_t i = 0; i < clips.Size(); ++i)
		{
			const AnimationSet::Clip& clip = clips.At(i);
			const ClipSettings& s = clip.settings;
			if (s.turnSpeed != 0.f || (s.moveSpeed != 0.f && s.direction != ClipSettings::Direction::None))
				throw std::invalid_argument(std::format(
					"AnimatedObject: clip '{}' moves the object, which needs a kinematic body", clip.name));
		}
	}

	glm::vec3 LocalDirection(ClipSettings::Direction direction)
	{
		using enum ClipSettings::Direction;
		switch (direction)
		{
			case Forward: return { 0.f, 0.f, -1.f };
			case Backward: return { 0.f, 0.f, 1.f };
			case Left: return { -1.f, 0.f, 0.f };
			case Right: return { 1.f, 0.f, 0.f };
			case None: break;
		}
		return glm::vec3(0.f);
	}
}

AnimatedObject::AnimatedObject(PhysicsWorld& world, Desc desc, std::shared_ptr<const AnimationSet> clips, std::uint32_t seed):
	SceneObject(world, std::move(desc)),
	machine(std::move(clips), seed),
	animator(RequireBones(GetVisual()))
{
	RequireKinematicIfMoving(machine.Clips(), Body());
	RequireCompatible(machine.Clips(), GetVisual().model->Bones());
	animator.Play(machine.CurrentClip().animation);
}

void AnimatedObject::Update(float dt)
{
	if (controller)
		controller->Update(*this, dt);

	if (machine.Update(dt))
		animator.Play(machine.CurrentClip().animation);

	ApplyClipMotion(dt);
	animator.Update(dt);
}

void AnimatedObject::ApplyClipMotion(float dt)
{
	const float pendingDegrees = std::exchange(pendingTurn, 0.f); //input during a pause is dropped, not saved up
	if (dt <= 0.f) return;

	const ClipSettings& settings = machine.CurrentSettings();
	const float turnDegrees = pendingDegrees + settings.turnSpeed * dt;
	const bool turns = turnDegrees != 0.f;
	const bool moves = settings.moveSpeed != 0.f && settings.direction != ClipSettings::Direction::None;
	if (!turns && !moves) return;

	//Position() and Rotation() return the commanded pose of a kinematic body, not a stepped one,
	//so the movement per frame does not depend on the physics rate.
	glm::quat rotation = Rotation();
	if (turns)
	{
		const glm::quat yaw = glm::angleAxis(-glm::radians(turnDegrees), glm::vec3(0.f, 1.f, 0.f));
		rotation = glm::normalize(yaw * rotation);
	}

	glm::vec3 position = Position();
	if (moves)
	{
		const glm::vec3 motion = rotation * LocalDirection(settings.direction) * (settings.moveSpeed * dt);
		const RigidBody* body = Body();
		position = body ? CollideAndSlide(*body, position, rotation, motion) : position + motion;
	}
		

	Move(position, rotation);
}

void AnimatedObject::SetController(std::unique_ptr<IController> newController)
{
	if (newController)
		newController->OnAttach(*this);
	controller = std::move(newController);
}

void AnimatedObject::UploadPose(const ShaderProgram& shader) const
{
	animator.Upload(shader);
}