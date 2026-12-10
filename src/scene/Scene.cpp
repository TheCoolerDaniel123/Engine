#include "Scene.h"

#include "graphics/shader/ShaderNames.h" 
#include "graphics/shader/ShaderLibrary.h"
#include "graphics/texture/TextureLibrary.h"
#include "graphics/model/ModelLibrary.h"

#include "graphics/model/Primitives.h"

#include "objects/SceneObject.h"
#include "objects/AnimatedObject.h"
#include "objects/CapsuleFit.h"

#include "controllers/InputController.h"

#include "debug_overlay/DebugDraw.h"
#include "debug_overlay/DebugOptions.h"
#include "debug_overlay/DebugTools.h"
#include "debug_overlay/DepthViewer.h"
#include "debug_overlay/NormalsViewer.h"
#include "debug_overlay/PhysicsDebugDraw.h"

#include <glm/gtc/matrix_transform.hpp>

#include "core/Log.h"
#include <format>

namespace
{
	const glm::vec3 kBoxHalfExtents{ 0.8f };

	const glm::vec3 kBoxStart{ 1.5f, 15.f, -2.f };
	const glm::quat kBoxStartRotation = glm::angleAxis(glm::radians(30.f), glm::normalize(glm::vec3(1.f, 0.f, 1.f)));

	constexpr float kMouseSensitivity = 0.1f; //degrees of heading per pixel
	constexpr float kRadiusRatio = 0.2f; //capsule radius / height: the capsule follows the torso, limbs stick out

	Material DiffuseMaterial(std::shared_ptr<Texture> texture)
	{
		Material material;
		material.AddTexture(TextureRole::Diffuse, std::move(texture));
		return material;
	}

	InputController::Config ObjectControls()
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
			.look = {
				.degreesPerPixel = kMouseSensitivity,
				.leftClip = "TurnLeft",
				.rightClip = "TurnRight" } };
	}
}

Scene::Scene(
	ShaderLibrary& shaders, TextureLibrary& textures, ModelLibrary& models, 
	const ShadowLimits& shadowLimits, int width, int height)
	:
	modelShader(shaders.Get("model")),
	shadows(shaders.Get("shadow_dir"), shaders.Get("shadow_omni"), shadowLimits),
	skybox(
		shaders.Get("skybox"),
		textures.LoadCube({
			"skybox/right.jpg", "skybox/left.jpg", "skybox/top.jpg",
			"skybox/bottom.jpg", "skybox/front.jpg", "skybox/back.jpg" }))
{
	OnResize(width, height);

	freeCamera.SetPosition(glm::vec3(0.f, 4.f, 2.f));

	followCtrl.sensitivity = kMouseSensitivity;
	followCtrl.distance = 12.f;
	followCtrl.height = 6.f;

	shadows.params.dir.center = glm::vec3(0.f, 0.f, -5.f);
	lights.dir = DirLight{ .direction = glm::normalize(glm::vec3(-0.4f, -1.f, -0.6f)) };
	lights.point.push_back(PointLight{ .position = { 2.f, 1.f, -5.f }, .diffuse = { 1.f, 0.4f, 0.2f } });
	lights.point.push_back(PointLight{ .position = { 2.f, 3.f, -3.f }, .diffuse = { 1.f, 0.4f, 0.2f } });
	//shadows.SetUpdateInterval(3);

	SpotLight flashlight;
	flashlight.SetCone(12.5f, 17.5f);
	flashlight.position = glm::vec3(0.f, 4.f, 0.f);
	flashlight.direction = glm::vec3(0.0f, 0.0f, -1.0f);
	lights.spot.push_back(flashlight);

	//mutant
	auto run = std::make_shared<const Animation>(Animation::Load("assets/models/test/mutant/Running.dae"));
	auto stand = std::make_shared<const Animation>(Animation::Load("assets/models/test/mutant/Standing.dae"));
	auto atk = std::make_shared<const Animation>(Animation::Load("assets/models/test/mutant/Attacking.dae"));
	auto walkR = std::make_shared<const Animation>(Animation::Load("assets/models/test/mutant/WalkingR.dae"));
	auto walkL = std::make_shared<const Animation>(Animation::Load("assets/models/test/mutant/WalkingL.dae"));
	auto fall = std::make_shared<const Animation>(Animation::Load("assets/models/test/mutant/Falling.dae"));
	auto land = std::make_shared<const Animation>(Animation::Load("assets/models/test/mutant/Landing.dae"));
	auto clips = std::make_shared<AnimationSet>();
	clips->AddIdle("Idle", stand);
	clips->Add("Forward", run, { .moveSpeed = 3.f, .direction = ClipSettings::Direction::Forward });
	clips->Add("Back", run, { .moveSpeed = 2.f, .direction = ClipSettings::Direction::Backward });
	clips->Add("Left", walkL, { .moveSpeed = 2.f, .direction = ClipSettings::Direction::Left });
	clips->Add("Right", walkR, { .moveSpeed = 2.f, .direction = ClipSettings::Direction::Right });
	clips->Add("Attack", atk, { .turnSpeed = -10.f, .cycles = 1.f, .uninterruptible = true, .blocksLook = true, .blocksMovement = true });
	clips->Add("TurnLeft", walkL);
	clips->Add("TurnRight", walkR);
	clips->Add("Fall", fall);
	clips->Add("Land", land, { .uninterruptible = true, .blocksMovement = true });
	clips->SetAirClips({ .fall = "Fall", .land = "Land" });

	const auto model = models.Load("test/mutant/mutant.dae");

	SceneObject::Visual visual{
		.model = model,
		.rotation = glm::angleAxis(glm::radians(180.f), glm::vec3(0.f, 1.f, 0.f)),
		.scale = glm::vec3(4.f)};

	const CapsuleFit probe = FitCapsule(model->Bounds(), visual.rotation, visual.scale);
	const CapsuleFit fit = FitCapsule(model->Bounds(), visual.rotation, visual.scale, kRadiusRatio * probe.height);
	visual.offset = fit.visualOffset;

	auto object = std::make_unique<AnimatedObject>(physics,
		SceneObject::Desc{
			.position = { 4.f, fit.height, -4.f },
			.rotation = glm::angleAxis(glm::radians(90.f), glm::vec3(0.f, 1.f, 0.f)),
			.body = RigidBody::Desc{
				.shape = fit.shape,
				.type = BodyType::Kinematic,
				.group = CollisionGroup::Character,
				.mask = btBroadphaseProxy::DefaultFilter },
			.visual = std::move(visual) },
		std::move(clips));
	object->SetMotor({ .stepHeight = 0.2f * fit.height });
	object->EnableHitboxes(physics, { .radiusRatio = 0.4f });

	mutant = object.get();
	objects.push_back(std::move(object));

	//floor
	objects.push_back(std::make_unique<SceneObject>(physics,
		SceneObject::Desc{
			.body = RigidBody::Desc{
				.shape = CollisionShape::StaticPlane({ 0.f, 1.f, 0.f }, 0.f),
				.type = BodyType::Static,
				.restitution = 0.5f },
			.visual = {
				.model = Model::FromMesh(Primitives::Quad(10.f),
					DiffuseMaterial(textures.Load2D("test/wood.jpg", {.flipVertically = true }))),
				.rotation = glm::angleAxis(glm::radians(-90.f), glm::vec3(1.f, 0.f, 0.f)),
				.castsShadow = false } }));

	//wall
	objects.push_back(std::make_unique<SceneObject>(physics,
		SceneObject::Desc{
			.position = { 0.f, 0.f, -10.f },
			.rotation = glm::quat(glm::vec3(0.f, 1.f, 0.f), glm::normalize(glm::vec3(0.f, 0.f, 1.f))),
			.body = RigidBody::Desc{
				.shape = CollisionShape::StaticPlane({ 0.f, 1.f, 0.f }, 0.f),
				.type = BodyType::Static },
			.visual = {
				.model = Model::FromMesh(Primitives::Quad(10.f), DiffuseMaterial(textures.Load2D("test/wall.jpg", {.flipVertically = true }))),
				.rotation = glm::angleAxis(glm::radians(-90.f), glm::vec3(1.f, 0.f, 0.f)),
				.castsShadow = false } }));

	//falling box
	auto box = std::make_unique<SceneObject>(physics,
		SceneObject::Desc{
			.position = kBoxStart,
			.rotation = kBoxStartRotation,
			.body = RigidBody::Desc{
				.shape = CollisionShape::Box(kBoxHalfExtents),
				.type = BodyType::Dynamic,
				.mass = 8.f,
				.restitution = 0.5f },
			.visual = {
				.model = Model::FromMesh(Primitives::Box(kBoxHalfExtents),
					DiffuseMaterial(textures.Load2D("test/wood.jpg", {.flipVertically = true }))) } });
	testBox = box.get();
	objects.push_back(std::move(box));

	//test ladder
	const float h = fit.height;
	const auto addBlock = [&](const glm::vec3& center, const glm::vec3& half,
		const glm::quat& rotation = glm::quat(1.f, 0.f, 0.f, 0.f))
		{
			objects.push_back(std::make_unique<SceneObject>(physics, SceneObject::Desc{
				.position = center,
				.rotation = rotation,
				.body = RigidBody::Desc{.shape = CollisionShape::Box(half), .type = BodyType::Static },
				.visual = {.model = Model::FromMesh(Primitives::Box(half),
					DiffuseMaterial(textures.Load2D("test/wood.jpg", {.flipVertically = true }))) } }));
		};

	for (int i = 0; i < 3; ++i)
	{
		const float top = 0.1f * h * static_cast<float>(i + 1);
		addBlock({ -(0.6f + 0.4f * static_cast<float>(i)) * h, 0.5f * top, -4.f },
			{ 0.2f * h, 0.5f * top, 0.4f * h });
	}

	constexpr float kRampAngle = 49.f;
	constexpr float angle = glm::radians(kRampAngle);
	addBlock({ 0.5f * h + 0.8f * h * std::cos(angle), 0.8f * h * std::sin(angle), -4.f },
		{ 0.8f * h, 0.05f * h, 0.5f * h },
		glm::angleAxis(angle, glm::vec3(0.f, 0.f, 1.f)));
	
}

void Scene::OnResize(int w, int h)
{
	if (w == 0 || h == 0) return;
	const float aspect = static_cast<float>(w) / h;
	freeCamera.SetAspect(aspect);
	followCamera.SetAspect(aspect);
}

void Scene::Update(float dt, const InputHandler& input)
{
	freeCtrl.Update(freeCamera, input, dt);

	if (lights.spot.size() && 0)
	{
		lights.spot[0].position = activeCamera->Position() + activeCamera->Right();
		lights.spot[0].direction = activeCamera->Front();
	}

	if (input.KeyPressed(GLFW_KEY_C)) ToggleFollow(input);
	if (input.KeyPressed(GLFW_KEY_R)) testBox->Teleport(kBoxStart, kBoxStartRotation);
	if (input.MousePressed(GLFW_MOUSE_BUTTON_LEFT) && input.CursorCaptured()) Pick();

	for (const auto& o : objects) o->Update(dt);
	physics.Step(dt);

	if (activeCamera == &followCamera) followCtrl.Update(followCamera, mutant->Position(), mutant->HeadingDegrees(), input);
	else freeCtrl.Update(freeCamera, input, dt);
}

void Scene::Render()
{
	shadows.Render(lights, [this](const ShaderProgram& depth)
		{
			for (const auto& o : objects)
				if (o->CastsShadow())
					o->DrawGeometry(depth);
		});

	modelShader.Use();
	modelShader.Set(ShaderNames::Matrices::View, activeCamera->View());
	modelShader.Set(ShaderNames::Matrices::Projection, activeCamera->Projection());

	modelShader.Set(ShaderNames::Lighting::Uniforms::ViewPos, activeCamera->Position());
	modelShader.Set(ShaderNames::Settings::UseLighting, true);
	lights.Upload(modelShader);

	shadows.Bind(modelShader);

	for (const auto& o : objects) o->Draw(modelShader);

	skybox.Draw(*activeCamera);
}

void Scene::RenderDebug(DebugTools& tools, const DebugOptions& options)
{
	if (options.normals)
		for (const auto& o : objects)
			if (o->GetVisual().model)
			{
				tools.normals.Draw(*activeCamera, *o, .2f, 1);
				tools.lines.Axes(o->PoseMatrix(), 1.f); //object's frame, not the model matrix: scale would shrink the axes
				
				const Aabb& b = o->GetVisual().model->Bounds();
				tools.lines.Box(o->ModelMatrix() * glm::translate(glm::mat4(1.f), b.Center()),
					b.Size() / 2.f, glm::vec3(1.f, 0.f, 1.f));
			}

	if (options.lights)
	{
		for (const PointLight& l : lights.point)
			tools.lines.Sphere(l.position, 0.15f, l.diffuse);

		for (const SpotLight& l : lights.spot)
			tools.lines.Cone(l.position, l.direction, 2.f, std::acos(l.outerCutOff), l.diffuse);

		if (lights.dir)
			tools.lines.Frustum(shadows.DirLightSpace(), glm::vec3(1.f, 1.f, 0.f)); //the sun's shadow volume
		for (const glm::mat4& m : shadows.SpotLightSpaces())
			tools.lines.Frustum(m, glm::vec3(0.f, 1.f, 1.f));
	}

	if (options.physics > 0)
	{
		tools.physics.Draw(
			physics,
			options.physics == 1 ? PhysicsDebugDraw::Detail::Shapes : PhysicsDebugDraw::Detail::Everything);
	}
}

void Scene::RenderOverlay(DepthViewer& viewer, const DebugOptions& options)
{
	const float aspect = activeCamera->Aspect();
	constexpr float margin = -0.98f, height = 0.6f; //NDC: 0.3 of the window height
	const glm::vec4 square(margin, margin, margin + height / aspect, margin + height);
	const glm::vec4 cross(margin, margin, margin + height * 4.f / 3.f / aspect, margin + height);

	int index = options.shadowMap - 1; //0 = the sun
	if (index == 0)
	{
		viewer.ShowPlanar(shadows.DirMap(), false, 0.f, 0.f, square);
		return;
	}
	--index;

	const auto& spots = shadows.SpotMaps();
	if (index < static_cast<int>(spots.size()))
	{
		viewer.ShowPlanar(spots[index], true, shadows.params.spot.nearPlane, shadows.params.spot.farPlane, square);
		return;
	}
	index -= static_cast<int>(spots.size());

	const auto& points = shadows.PointMaps();
	if (index < static_cast<int>(points.size()))
		viewer.ShowCube(points[index], cross);
}

Scene::~Scene() {}

void Scene::ToggleFollow(const InputHandler& input)
{
	if (activeCamera == &followCamera)
	{
		mutant->SetController(nullptr);
		activeCamera = &freeCamera;
		return;
	}

	mutant->SetController(std::make_unique<InputController>(input, ObjectControls()));
	followCamera.SetOrientation(mutant->HeadingDegrees(), -15.f); //look along the heading, slightly down
	activeCamera = &followCamera;
}

void Scene::Pick()
{
	//The movement colliders of characters are skipped: their hitboxes are what a ray is meant to find.
	constexpr int mask = btBroadphaseProxy::AllFilter & ~CollisionGroup::Character;

	const glm::vec3 from = activeCamera->Position();
	const auto hit = physics.RayCast(from, from + activeCamera->Front() * 100.f, mask);
	if (!hit)
		return;

	if (const Hitboxes::Info* info = Hitboxes::FromBody(hit->body))
		Log::Message(std::format("hit bone '{}'", info->bone), Log::LOG_DEBUG);
	else if (SceneObject::FromBody(hit->body))
		Log::Message(std::format("hit an object, {:.1f} units away", hit->fraction * 100.f), Log::LOG_DEBUG);
}