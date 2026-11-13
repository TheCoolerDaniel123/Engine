#pragma once

#include <array>
#include <memory>
#include <string>
#include <vector>

#include <glm/vec3.hpp>

#include "graphics/texture/Texture.h"
#include "graphics/TextureUnits.h"

class ShaderProgram;

enum class TextureRole { Diffuse, Specular, Normal, Height };
static_assert(static_cast<unsigned>(TextureRole::Height) + 1 == kTextureRoleCount, "update kTextureRoleCount when adding a role");

class Material
{
	public:
		glm::vec3 specular{ 0.5f };
		float shininess = 32.f;
		float heightScale = 0.05f; //parallax depth, used only when a height map is present
		//TODO(parallax): the C++ side is done(tangents, height role, has_height / m_heightScale uniforms).
		//Remaining GLSL work: TBN in the static and skinned vertex shaders, ParallaxUV() in the fragment shader,
		//and the shifted UV for every material lookup (diffuse, specular, normal).
		//Needs a test model with a height map (map_Ka in the .mtl file).

		//Sampler names ("texture_diffuse1", "texture_diffuse2", ...) are built once, here.
		void AddTexture(TextureRole role, std::shared_ptr<Texture> texture);

		void Bind(const ShaderProgram& shader) const; //The shader must already be in use (glUseProgram).

	private:
		struct Slot
		{
			std::shared_ptr<Texture> texture;
			std::string uniform;
		};

		std::vector<Slot> slots;
		std::array<unsigned, 4> counts{}; //textures per role
};