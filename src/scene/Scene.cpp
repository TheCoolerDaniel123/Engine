#include "Scene.h"
#include "graphics/shader/ShaderLibrary.h"
#include "graphics/shader/ShaderNames.h"
#include "graphics/texture/TextureLibrary.h"
#include "graphics/model/Primitives.h"

#include <glm/gtc/matrix_transform.hpp>

Scene::Scene(ShaderLibrary& shaders, TextureLibrary& textures, const ShadowLimits& shadowLimits, int w, int h) :
	modelShader(shaders.Get("model")),
	imported(LoadModel("assets/models/test/mutant/mutant.dae", textures)),
	modelMatrix(
		glm::translate(glm::mat4(1.f), glm::vec3(0.f, 0.f, -4.f)) *
		glm::rotate(glm::mat4(1.f), glm::radians(-90.f), glm::vec3(0.f, 1.f, 0.f)) *
		glm::scale(glm::mat4(1.f), glm::vec3(4.f))),
	
	floor(Primitives::Quad(10.f)),
	floorMatrix(glm::rotate(glm::mat4(1.f), glm::radians(-90.f), glm::vec3(1.f, 0.f, 0.f))),

	wall(Primitives::Quad(10.f)),
	wallMatrix(glm::translate(glm::mat4(1.f), glm::vec3(0.f, 0.f, -10.f))),
	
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

	SpotLight flashlight;
	flashlight.SetCone(12.5f, 17.5f);
	lights.spot.push_back(flashlight);

	floorMaterial.AddTexture(TextureRole::Diffuse, textures.Load2D("test/wood.jpg", { .flipVertically = true }));
	wallMaterial.AddTexture(TextureRole::Diffuse, textures.Load2D("test/wall.jpg", { .flipVertically = true }));

	//shadows.SetUpdateInterval(3);

	if (imported.IsAnimated())
	{
		animator = std::make_unique<Animator>(imported.bones);
		animator->Play(std::make_shared<const Animation>(Animation::Load("assets/models/test/mutant/Boxing.dae")));
	}
}

void Scene::OnResize(int w, int h)
{
	if (w == 0 || h == 0) return;
	freeCamera.SetAspect(static_cast<float>(w) / h);
}

void Scene::Update(float dt, const InputHandler& input)
{
	freeCtrl.Update(freeCamera, input, dt);

	if (lights.spot.size())
	{
		lights.spot[0].position = activeCamera->Position() + activeCamera->Right();
		lights.spot[0].direction = activeCamera->Front();
	}

	if (animator) animator->Update(dt);
}

void Scene::Render()
{
	shadows.Render(lights, [this](const ShaderProgram& depth)
		{
			depth.Set(ShaderNames::Matrices::Model, modelMatrix);
			if (animator) animator->Upload(depth);
			else depth.Set(ShaderNames::Settings::UseAnimation, false);
			imported.model.DrawGeometry(); //the floor only receives shadows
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

	modelShader.Set(ShaderNames::Matrices::Model, modelMatrix);
	imported.model.Draw(modelShader);

	modelShader.Set(ShaderNames::Settings::UseAnimation, false);

	modelShader.Set(ShaderNames::Matrices::Model, floorMatrix);
	floorMaterial.Bind(modelShader);
	floor.Draw();

	modelShader.Set(ShaderNames::Matrices::Model, wallMatrix);
	wallMaterial.Bind(modelShader);
	wall.Draw();

	//skybox.Draw(*activeCamera);
}