#include "Scene.h"
#include "graphics/ShaderLibrary.h"
#include "graphics/ShaderNames.h"
#include "graphics/TextureLibrary.h"

Scene::Scene(ShaderLibrary& shaders, TextureLibrary& textures, int w, int h)
	: simple(shaders.Get("simple"))
	, testTexture(textures.Load2D("wall.jpg", { .flipVertically = true, .srgb = false }))
{
	OnResize(w, h);

	// position (xyz), color (rgb), uv
	const float vertices[] = {
		-1.f, -1.f, -3.f,   1.f, 0.f, 0.f,   0.f, 0.f,
		 1.f, -1.f, -3.f,   0.f, 1.f, 0.f,   1.f, 0.f,
		 0.f,  1.f, -3.f,   0.f, 0.f, 1.f,   0.5f, 1.f,
	};
	constexpr GLsizei stride = 8 * sizeof(float);

	glGenVertexArrays(1, &triangleVao);
	glGenBuffers(1, &triangleVbo);

	glBindVertexArray(triangleVao);
	glBindBuffer(GL_ARRAY_BUFFER, triangleVbo);
	glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float)));
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)(6 * sizeof(float)));
	glEnableVertexAttribArray(2);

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
	simple.Set("view", activeCamera->View());
	simple.Set("projection", activeCamera->Projection());

	simple.Set("tex", 0);
	testTexture->Bind(0);

	glBindVertexArray(triangleVao);
	glDrawArrays(GL_TRIANGLES, 0, 3);
	glBindVertexArray(0);
}