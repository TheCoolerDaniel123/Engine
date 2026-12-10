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
		if (!visual.model->IsSkinned())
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

	//The displacement a clip implies for one frame, in the object's own frame.
	glm::vec3 ClipMotion(const ClipSettings& settings, float dt)
	{
		if (settings.moveSpeed == 0.f)
			return glm::vec3(0.f);
		return LocalDirection(settings.direction) * (settings.moveSpeed * dt);
	}
}

AnimatedObject::AnimatedObject(PhysicsWorld& world, Desc desc, std::shared_ptr<const AnimationSet> clips, std::uint32_t seed):
	SceneObject(world, std::move(desc)),
	machine(std::move(clips), seed),
	animator(RequireBones(GetVisual())),
	locomotion(*this)
{
	RequireKinematicIfMoving(machine.Clips(), Body());
	RequireCompatible(machine.Clips(), GetVisual().model->Bones());
	animator.Play(machine.CurrentClip().animation);
}

void AnimatedObject::Update(float dt)
{
	if (controller)
		controller->Update(*this, dt);

	if (locomotion.HasMotor())
		machine.SetGrounded(locomotion.Grounded(), dt); //after the controller: a landing gives way to nothing

	bool clipChanged = false;
	if (machine.Update(dt))
	{
		animator.Play(machine.CurrentClip().animation);
		clipChanged = true; //the pose may jump: the hitboxes must not turn that into a velocity
	}

	const ClipSettings& settings = machine.CurrentSettings();
	locomotion.Update(ClipMotion(settings, dt), settings.turnSpeed * dt, dt);
	animator.Update(dt);

	if (hitboxes)
		hitboxes->Update(animator.FinalMatrices(), ModelMatrix(), std::exchange(hitboxesJumped, false) || clipChanged);
}

void AnimatedObject::Teleport(const glm::vec3& position, const glm::quat& rotation)
{
	SceneObject::Teleport(position, rotation);
	locomotion.Reset();
	hitboxesJumped = true;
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

void AnimatedObject::EnableHitboxes(PhysicsWorld& world, const Hitboxes::Config& config)
{
	const Visual& visual = GetVisual();
	hitboxes = std::make_unique<Hitboxes>(
		*this, world, *visual.model, visual.scale.y, config,
		animator.FinalMatrices(), ModelMatrix());
}