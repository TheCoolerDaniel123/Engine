#pragma once

#include <array>
#include <memory>
#include <string>
#include <vector>

#include <glm/vec3.hpp>

#include "graphics/Texture.h"

class ShaderProgram;

enum class TextureRole { Diffuse, Specular, Normal, Height };

class Material
{
	public:
		glm::vec3 specular{ 0.5f };
		float shininess = 32.f;

		//Sampler names ("texture_diffuse1", "texture_diffuse2", ...) are built once, here.
		void AddTexture(TextureRole role, std::shared_ptr<Texture> texture);

		//The shader must already be in use (glUseProgram).
		void Bind(const ShaderProgram& shader) const;

	private:
		struct Slot
		{
			std::shared_ptr<Texture> texture;
			std::string uniform;
		};

		std::vector<Slot> slots;
		std::array<unsigned, 4> counts{}; //textures per role
};