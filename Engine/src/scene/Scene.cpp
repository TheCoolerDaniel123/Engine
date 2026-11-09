#include "Scene.h"
#include "graphics/ShaderLibrary.h"
#include "graphics/ShaderNames.h"

Scene::Scene(ShaderLibrary& shaders, int w, int h)
	: simple(shaders.Get("simple"))
{
	OnResize(w, h);

	// position (xyz), color (rgb)
	const float vertices[] = {
		-1.f, -1.f, -3.f,   1.f, 0.f, 0.f,
		 1.f, -1.f, -3.f,   0.f, 1.f, 0.f,
		 0.f,  1.f, -3.f,   0.f, 0.f, 1.f,
	};

	glGenVertexArrays(1, &triangleVao);
	glGenBuffers(1, &triangleVbo);

	glBindVertexArray(triangleVao);
	glBindBuffer(GL_ARRAY_BUFFER, triangleVbo);
	glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
	glEnableVertexAttribArray(1);

	glBindVertexArray(0);
}

Scene::~Scene()
{
	glDeleteBuffers(1, &triangleVbo);
	glDeleteVertexArrays(1, &triangleVao);
}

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
	simple.Use();
	simple.Set(ShaderNames::Matrices::View, activeCamera->View());
	simple.Set(ShaderNames::Matrices::Projection, activeCamera->Projection());

	glBindVertexArray(triangleVao);
	glDrawArrays(GL_TRIANGLES, 0, 3);
	glBindVertexArray(0);
}