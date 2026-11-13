#include "Scene.h"
#include "graphics/ShaderLibrary.h"
#include "graphics/ShaderNames.h"
#include "graphics/TextureLibrary.h"

namespace
{
	Mesh MakeTestTriangle()
	{
		Vertex a, b, c;
		a.position = { -1.f, -1.f, -3.f }; a.color = { 1.f, 0.f, 0.f }; a.uv = { 0.f, 0.f };
		b.position = { 1.f, -1.f, -3.f }; b.color = { 0.f, 1.f, 0.f }; b.uv = { 1.f, 0.f };
		c.position = { 0.f,  1.f, -3.f }; c.color = { 0.f, 0.f, 1.f }; c.uv = { 0.5f, 1.f };

		const std::vector<Vertex> vertices = { a, b, c };
		return Mesh(vertices, {}, VertexAttr::Position | VertexAttr::TexCoords | VertexAttr::Color);
	}
}

Scene::Scene(ShaderLibrary& shaders, TextureLibrary& textures, int w, int h)
	: simple(shaders.Get("simple"))
	, triangle(MakeTestTriangle())
{
	OnResize(w, h);
	triangleMaterial.AddTexture(TextureRole::Diffuse, textures.Load2D("wall.jpg", { .flipVertically = true }));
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

	triangleMaterial.Bind(simple);
	triangle.Draw();
}