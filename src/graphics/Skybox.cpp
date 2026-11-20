#include "Skybox.h"

#include <stdexcept>

#include <glm/glm.hpp>

#include "camera/Camera.h"
#include "graphics/model/Primitives.h"
#include "graphics/shader/ShaderProgram.h"

Skybox::Skybox(ShaderProgram& s, std::shared_ptr<Texture> map):
	shader(s),
	cubemap(std::move(map)),
	cube(Primitives::SkyboxCube())
{
	if (!cubemap || cubemap->Target() != GL_TEXTURE_CUBE_MAP)
		throw std::invalid_argument("Skybox needs a cube map texture");
}

void Skybox::Draw(const Camera& camera) const
{
	glDepthFunc(GL_LEQUAL); //the sky sits at depth 1.0 (see the vertex shader)

	shader.Use();
	shader.Set("view", glm::mat4(glm::mat3(camera.View()))); //drop the translation
	shader.Set("projection", camera.Projection());
	shader.Set("skybox", 0);
	cubemap->Bind(0);
	cube.Draw();

	glDepthFunc(GL_LESS);
}