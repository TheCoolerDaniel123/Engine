#pragma once

#include <memory>

#include "graphics/Mesh.h"
#include "graphics/Texture.h"

class Camera;
class ShaderProgram;

class Skybox
{
	public:
		Skybox(ShaderProgram& shader, std::shared_ptr<Texture> cubemap);

		void Draw(const Camera& camera) const; //Draw after all opaque geometry.

	private:
		ShaderProgram& shader;
		std::shared_ptr<Texture> cubemap;
		Mesh cube;
};