#include "objects/CharacterPrefab.h"

#include <utility>

#include "graphics/model/ModelLibrary.h"
#include "objects/AnimatedObject.h"
#include "physics/CollisionGroups.h"

CharacterPrefab::CharacterPrefab(CharacterDef definition, ModelLibrary& models)
	:
	def(std::move(definition)),
	model(models.Load(def.model)),
	facing(glm::angleAxis(glm::radians(def.facingDegrees), glm::vec3(0.f, 1.f, 0.f)))
{
	const glm::vec3 scale(def.scale);
	const CapsuleFit probe = FitCapsule(model->Bounds(), facing, scale);
	fit = FitCapsule(model->Bounds(), facing, scale, def.radiusRatio * probe.height);

	auto set = std::make_shared<AnimationSet>();
	for (const CharacterDef::Clip& clip : def.clips)
	{
		auto animation = models.LoadAnimation(clip.file);
		if (clip.idle)
			set->AddIdle(clip.name, std::move(animation), clip.settings);
		else
			set->Add(clip.name, std::move(animation), clip.settings);
	}
	if (def.air)
		set->SetAirClips(*def.air);
	clips = std::move(set);
}

std::unique_ptr<AnimatedObject> CharacterPrefab::Spawn(PhysicsWorld& world, const glm::vec3& position,
	const glm::quat& rotation) const
{
	auto object = std::make_unique<AnimatedObject>(world,
		SceneObject::Desc{
			.position = position,
			.rotation = rotation,
			.body = RigidBody::Desc{
				.shape = fit.shape,
				.type = BodyType::Kinematic,
				.group = CollisionGroup::Character,
				.mask = btBroadphaseProxy::DefaultFilter },
			.visual = {
				.model = model,
				.offset = fit.visualOffset,
				.rotation = facing,
				.scale = glm::vec3(def.scale) } },
				clips);

	KinematicMotor::Config motor = def.motor;
	motor.stepHeight = def.stepHeightRatio * fit.height;
	object->SetMotor(motor);
	object->EnableHitboxes(world, def.hitboxes);
	object->SetIdleOrder(def.idleOrder);
	return object;
}
