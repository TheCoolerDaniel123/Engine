#include "Scene.h"
#include "graphics/ShaderLibrary.h"
#include "graphics/ShaderNames.h"
#include "graphics/TextureLibrary.h"

#include <glm/gtc/matrix_transform.hpp>

Scene::Scene(ShaderLibrary& shaders, TextureLibrary& textures, int w, int h) :
	modelShader(shaders.Get("model")),
	imported(LoadModel("assets/models/test/speaker/speaker.dae", textures)),
	skybox(
		shaders.Get("skybox"),
		textures.LoadCube({
			"skybox/right.jpg", "skybox/left.jpg", "skybox/top.jpg",
			"skybox/bottom.jpg", "skybox/front.jpg", "skybox/back.jpg" }))
{
	OnResize(w, h);

	lights.dir = DirLight{ .direction = glm::normalize(glm::vec3(-0.4f, -1.f, -0.6f)) };
	lights.point.push_back(PointLight{ .position = { 2.f, 1.f, -5.f }, .diffuse = { 1.f, 0.4f, 0.2f } });

	SpotLight flashlight;
	flashlight.SetCone(12.5f, 17.5f);
	lights.spot.push_back(flashlight);
}

void Scene::OnResize(int w, int h)
{
	if (w == 0 || h == 0) return;
	freeCamera.SetAspect(static_cast<float>(w) / h);
}

void Scene::Update(float dt, const InputHandler& input)
{
	freeCtrl.Update(freeCamera, input, dt);
	lights.spot[0].position = activeCamera->Position();
	lights.spot[0].direction = activeCamera->Front();
}

void Scene::Render()
{
	modelShader.Use();
	modelShader.Set(ShaderNames::Matrices::View, activeCamera->View());
	modelShader.Set(ShaderNames::Matrices::Projection, activeCamera->Projection());
	modelShader.Set(ShaderNames::Matrices::Model, glm::translate(glm::mat4(1.f), glm::vec3(0.f, 0.f, -5.f)));

	modelShader.Set(ShaderNames::Lighting::Uniforms::ViewPos, activeCamera->Position());
	lights.Upload(modelShader);

	imported.model.Draw(modelShader);

	skybox.Draw(*activeCamera);
}