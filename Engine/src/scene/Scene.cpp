#include "Scene.h"

Scene::Scene(int w, int h) { OnResize(w, h); }

void Scene::OnResize(int w, int h)
{
	if (w == 0 || h == 0) return;
	freeCamera.SetAspect(static_cast<float>(w) / h);
}

void Scene::Update(float dt, const InputHandler& input)
{
	freeCtrl.Update(freeCamera, input, dt);
}

void Scene::Render()
{

}