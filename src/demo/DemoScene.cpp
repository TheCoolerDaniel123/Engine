#include "demo/DemoScene.h"

#include <cmath>
#include <format>

#include <glm/gtc/matrix_transform.hpp>

#include "core/Log.h"
#include "graphics/model/ModelLibrary.h"
#include "graphics/model/Primitives.h"
#include "graphics/texture/TextureLibrary.h"
#include "objects/AnimatedObject.h"

namespace
{
	constexpr int kRespawnBoxKey = GLFW_KEY_R;
	constexpr int kRespawnHeroKey = GLFW_KEY_T;
	constexpr float kPickRange = 100.f;

	const glm::vec3 kBoxHalfExtents{ 0.8f };
	const glm::vec3 kBoxStart{ 1.5f, 15.f, -2.f };
	const glm::quat kBoxStartRotation = glm::angleAxis(glm::radians(30.f), glm::normalize(glm::vec3(1.f, 0.f, 1.f)));

	const glm::vec3 kHeroStart{ 4.f, 0.f, -4.f };
	const glm::quat kHeroStartRotation = glm::angleAxis(glm::radians(90.f), glm::vec3(0.f, 1.f, 0.f));

	constexpr float kRampAngleDegrees = 49.f; //the character stands on slopes up to 50 degrees

	Material DiffuseMaterial(std::shared_ptr<Texture> texture)
	{
		Material material;
		material.AddTexture(TextureRole::Diffuse, std::move(texture));
		return material;
	}

	CharacterDef MutantDef()
	{
		using Direction = ClipSettings::Direction;

		return {
			.model = "test/mutant/mutant.dae",
			.scale = 4.f,
			.facingDegrees = 180.f, //the model faces +Z, "forward" is -Z
			.radiusRatio = 0.2f,
			.stepHeightRatio = 0.2f,
			.hitboxes = {.radiusRatio = 0.4f },
			.clips = {
				{.name = "Idle", .file = "test/mutant/Standing.dae", .idle = true },
				{.name = "Idle2", .file = "test/mutant/StandingLooking.dae", .idle = true },
				{.name = "Forward", .file = "test/mutant/Running.dae", .settings = {.moveSpeed = 3.f, .direction = Direction::Forward } },
				{.name = "Back", .file = "test/mutant/Running.dae", .settings = {.moveSpeed = 2.f, .direction = Direction::Backward } },
				{.name = "Left", .file = "test/mutant/WalkingL.dae", .settings = {.moveSpeed = 2.f, .direction = Direction::Left } },
				{.name = "Right", .file = "test/mutant/WalkingR.dae", .settings = {.moveSpeed = 2.f, .direction = Direction::Right } },
				{.name = "Attack", .file = "test/mutant/Attacking.dae", .settings = {.turnSpeed = -10.f, .cycles = 1.f, .uninterruptible = true, .blocksLook = true, .blocksMovement = true } },
				{.name = "TurnLeft", .file = "test/mutant/WalkingL.dae" },
				{.name = "TurnRight", .file = "test/mutant/WalkingR.dae" },
				{.name = "Fall", .file = "test/mutant/Falling.dae" },
				{.name = "Land", .file = "test/mutant/Landing.dae", .settings = {.uninterruptible = true, .blocksMovement = true } } },
			.air = AnimationSet::AirClips{.fall = "Fall", .land = "Land" } };
	}

	InputController::Config HeroControls()
	{
		using Role = InputController::Role;
		using Trigger = InputController::Trigger;

		return {
			.bindings = {
				{.button = Button::Mouse(GLFW_MOUSE_BUTTON_LEFT), .clip = "Attack", .role = Role::Action, .trigger = Trigger::Pressed },
				{.button = Button::Key(GLFW_KEY_W), .clip = "Forward" },
				{.button = Button::Key(GLFW_KEY_S), .clip = "Back" },
				{.button = Button::Key(GLFW_KEY_A), .clip = "Left" },
				{.button = Button::Key(GLFW_KEY_D), .clip = "Right" } },
			.look = {.leftClip = "TurnLeft", .rightClip = "TurnRight" } }; //the sensitivity comes from the scene
	}
}

DemoScene::DemoScene(ShaderLibrary& shaders, TextureLibrary& textures, ModelLibrary& models,
	const ShadowLimits& shadowLimits, int width, int height)
	:
	Scene(shaders, textures, shadowLimits, width, height),
	mutant(MutantDef(), models)
{
	//---light---
	ShadowParams().dir.center = glm::vec3(0.f, 0.f, -5.f);
	Lights().dir = DirLight{ .direction = glm::normalize(glm::vec3(-0.4f, -1.f, -0.6f)) };
	Lights().point.push_back(PointLight{ .position = { 2.f, 1.f, -5.f }, .diffuse = { 1.f, 0.4f, 0.2f } });
	Lights().point.push_back(PointLight{ .position = { 2.f, 3.f, -3.f }, .diffuse = { 1.f, 0.4f, 0.2f } });

	SpotLight spot;
	spot.SetCone(12.5f, 17.5f);
	spot.position = glm::vec3(0.f, 4.f, 0.f);
	spot.direction = glm::vec3(0.f, 0.f, -1.f);
	Lights().spot.push_back(spot);

	//---world---
	const auto wood = textures.Load2D("test/wood.jpg", { .flipVertically = true });
	const auto wall = textures.Load2D("test/wall.jpg", { .flipVertically = true });

	//the floor: a plane that receives shadows only
	Add(std::make_unique<SceneObject>(Physics(),
		SceneObject::Desc{
			.body = RigidBody::Desc{
				.shape = CollisionShape::StaticPlane({ 0.f, 1.f, 0.f }, 0.f),
				.type = BodyType::Static,
				.restitution = 0.5f },
			.visual = {
				.model = Model::FromMesh(Primitives::Quad(10.f), DiffuseMaterial(wood)),
				.rotation = glm::angleAxis(glm::radians(-90.f), glm::vec3(1.f, 0.f, 0.f)),
				.castsShadow = false } }));

	//the wall: the plane faces +Z
	Add(std::make_unique<SceneObject>(Physics(),
		SceneObject::Desc{
			.position = { 0.f, 0.f, -10.f },
			.rotation = glm::quat(glm::vec3(0.f, 1.f, 0.f), glm::vec3(0.f, 0.f, 1.f)),
			.body = RigidBody::Desc{
				.shape = CollisionShape::StaticPlane({ 0.f, 1.f, 0.f }, 0.f),
				.type = BodyType::Static },
			.visual = {
				.model = Model::FromMesh(Primitives::Quad(10.f), DiffuseMaterial(wall)),
				.rotation = glm::angleAxis(glm::radians(-90.f), glm::vec3(1.f, 0.f, 0.f)),
				.castsShadow = false } }));

	//a box that falls and can be pushed
	auto crate = std::make_unique<SceneObject>(Physics(),
		SceneObject::Desc{
			.position = kBoxStart,
			.rotation = kBoxStartRotation,
			.body = RigidBody::Desc{
				.shape = CollisionShape::Box(kBoxHalfExtents),
				.type = BodyType::Dynamic,
				.mass = 8.f,
				.restitution = 0.5f },
			.visual = {
				.model = Model::FromMesh(Primitives::Box(kBoxHalfExtents), DiffuseMaterial(wood)) } });
	box = crate.get();
	Add(std::move(crate));

	//steps and a ramp, sized after the character
	const float h = mutant.Height();
	const auto addBlock = [&](const glm::vec3& center, const glm::vec3& half,
		const glm::quat& rotation = glm::quat(1.f, 0.f, 0.f, 0.f))
		{
			Add(std::make_unique<SceneObject>(Physics(),
				SceneObject::Desc{
					.position = center,
					.rotation = rotation,
					.body = RigidBody::Desc{.shape = CollisionShape::Box(half), .type = BodyType::Static },
					.visual = {.model = Model::FromMesh(Primitives::Box(half), DiffuseMaterial(wood)) } }));
		};

	for (int i = 0; i < 3; ++i)
	{
		const float top = 0.1f * h * static_cast<float>(i + 1);
		addBlock({ -(0.6f + 0.4f * static_cast<float>(i)) * h, 0.5f * top, -4.f },
			{ 0.2f * h, 0.5f * top, 0.4f * h });
	}

	const float angle = glm::radians(kRampAngleDegrees);
	addBlock({ 0.5f * h + 0.8f * h * std::cos(angle), 0.8f * h * std::sin(angle), -4.f },
		{ 0.8f * h, 0.05f * h, 0.5f * h },
		glm::angleAxis(angle, glm::vec3(0.f, 0.f, 1.f)));

	//---the character---
	auto spawned = mutant.Spawn(Physics(), kHeroStart, kHeroStartRotation);
	hero = spawned.get();
	Add(std::move(spawned));
	Control(hero, HeroControls());
}

void DemoScene::Update(float dt, const InputHandler& input)
{
	if (input.KeyPressed(kRespawnBoxKey))
		box->Teleport(kBoxStart, kBoxStartRotation);
	if (input.KeyPressed(kRespawnHeroKey))
		hero->Teleport(kHeroStart, kHeroStartRotation);

	if (input.MousePressed(GLFW_MOUSE_BUTTON_LEFT) && input.CursorCaptured())
		if (const auto hit = PickFromCamera(kPickRange))
		{
			if (const Hitboxes::Info* info = Hitboxes::FromBody(hit->body))
				Log::Message(std::format("hit bone '{}'", info->bone), Log::LOG_DEBUG);
			else if (SceneObject::FromBody(hit->body))
				Log::Message(std::format("hit an object, {:.1f} units away", hit->fraction * kPickRange), Log::LOG_DEBUG);
		}

	Scene::Update(dt, input);
}
