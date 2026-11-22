#include "Scene.h"

#include "graphics/shader/ShaderNames.h" //
#include "graphics/shader/ShaderLibrary.h"
#include "graphics/texture/TextureLibrary.h"
#include "graphics/model/ModelLibrary.h"

#include "graphics/model/Primitives.h"
#include "graphics/model/ModelUniforms.h" //

#include "debug_overlay/DebugDraw.h"
#include "debug_overlay/DebugOptions.h"
#include "debug_overlay/DebugTools.h"
#include "debug_overlay/DepthViewer.h"
#include "debug_overlay/NormalsViewer.h"
#include "debug_overlay/PhysicsDebugDraw.h"

#include <glm/gtc/matrix_transform.hpp>

namespace
{
	const glm::vec3 kBoxHalfExtents{ 0.8f };

	const glm::vec3 kBoxStart{ 1.5f, 15.f, -2.f };
	const glm::quat kBoxStartRotation = glm::angleAxis(glm::radians(30.f), glm::normalize(glm::vec3(1.f, 0.f, 1.f)));

	Material DiffuseMaterial(std::shared_ptr<Texture> texture)
	{
		Material material;
		material.AddTexture(TextureRole::Diffuse, std::move(texture));
		return material;
	}
}

Scene::Scene(
	ShaderLibrary& shaders, TextureLibrary& textures, ModelLibrary& models, 
	const ShadowLimits& shadowLimits, int w, int h)
	:
	modelShader(shaders.Get("model")),
	imported(models.Load("test/mutant/mutant.dae")),
	modelMatrix(
		glm::translate(glm::mat4(1.f), glm::vec3(0.f, 0.f, -4.f))*
		glm::rotate(glm::mat4(1.f), glm::radians(-90.f), glm::vec3(0.f, 1.f, 0.f))*
		glm::scale(glm::mat4(1.f), glm::vec3(4.f))),
	shadows(shaders.Get("shadow_dir"), shaders.Get("shadow_omni"), shadowLimits),
	skybox(
		shaders.Get("skybox"),
		textures.LoadCube({
			"skybox/right.jpg", "skybox/left.jpg", "skybox/top.jpg",
			"skybox/bottom.jpg", "skybox/front.jpg", "skybox/back.jpg" }))
{
	OnResize(w, h);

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

	if (imported->IsAnimated())
	{
		animator = std::make_unique<Animator>(imported->Bones());
		animator->Play(std::make_shared<const Animation>(Animation::Load("assets/models/test/mutant/Boxing.dae")));
	}

	//floor
	objects.push_back(std::make_unique<SceneObject>(physics, SceneObject::Desc{
		.body = RigidBody::Desc{
			.shape = CollisionShape::StaticPlane({ 0.f, 1.f, 0.f }, 0.f),
			.type = BodyType::Static,
			.restitution = 0.5f },
		.visual = {
			.model = Model::Single(Primitives::Quad(10.f),
				DiffuseMaterial(textures.Load2D("test/wood.jpg", {.flipVertically = true }))),
			.rotation = glm::angleAxis(glm::radians(-90.f), glm::vec3(1.f, 0.f, 0.f)),
			.castsShadow = false } }));

	//wall
	objects.push_back(std::make_unique<SceneObject>(physics, SceneObject::Desc{
		.position = { 0.f, 0.f, -10.f },
		.visual = {
			.model = Model::Single(Primitives::Quad(10.f), DiffuseMaterial(textures.Load2D("test/wall.jpg", {.flipVertically = true }))),
			.castsShadow = false } }));

	//falling box
	auto box = std::make_unique<SceneObject>(physics, SceneObject::Desc{
		.position = kBoxStart,
		.rotation = kBoxStartRotation,
		.body = RigidBody::Desc{
			.shape = CollisionShape::Box(kBoxHalfExtents),
			.type = BodyType::Dynamic,
			.mass = 8.f,
			.restitution = 0.5f },
		.visual = {
			.model = Model::Single(Primitives::Box(kBoxHalfExtents),
				DiffuseMaterial(textures.Load2D("test/wood.jpg", {.flipVertically = true }))) } });
	testBox = box.get();
	objects.push_back(std::move(box));
}

void Scene::OnResize(int w, int h)
{
	if (w == 0 || h == 0) return;
	freeCamera.SetAspect(static_cast<float>(w) / h);
}

void Scene::Update(float dt, const InputHandler& input)
{
	freeCtrl.Update(freeCamera, input, dt);

	if (lights.spot.size() && 0)
	{
		lights.spot[0].position = activeCamera->Position() + activeCamera->Right();
		lights.spot[0].direction = activeCamera->Front();
	}

	if (input.KeyPressed(GLFW_KEY_R)) testBox->Teleport(kBoxStart, kBoxStartRotation);

	for (const auto& o : objects) o->Update(dt);
	if (animator) animator->Update(dt);
	physics.Step(dt);
}

void Scene::Render()
{
	shadows.Render(lights, [this](const ShaderProgram& depth)
		{
			depth.Set(ShaderNames::Matrices::Model, modelMatrix);
			if (animator) animator->Upload(depth);
			else depth.Set(ShaderNames::Settings::UseAnimation, false);
			imported->DrawGeometry();

			for (const auto& o : objects) o->DrawShadow(depth);
		});

	modelShader.Use();
	modelShader.Set(ShaderNames::Matrices::View, activeCamera->View());
	modelShader.Set(ShaderNames::Matrices::Projection, activeCamera->Projection());
	modelShader.Set(ShaderNames::Lighting::Uniforms::ViewPos, activeCamera->Position());
	modelShader.Set(ShaderNames::Settings::UseLighting, true);
	if (animator) animator->Upload(modelShader);
	else modelShader.Set(ShaderNames::Settings::UseAnimation, false);

	lights.Upload(modelShader);
	shadows.Bind(modelShader);

	SetModelMatrix(modelShader, modelMatrix);
	imported->Draw(modelShader);

	for (const auto& o : objects) o->Draw(modelShader);

	skybox.Draw(*activeCamera);
}

void Scene::RenderDebug(DebugTools& tools, const DebugOptions& options)
{
	if (options.normals)
	{
		tools.normals.Draw(*activeCamera, modelMatrix, *(imported.get()), animator.get()); //TODO change when AnimObject is added
		tools.lines.Axes(modelMatrix, 1.f);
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