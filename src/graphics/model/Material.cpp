#include "Material.h"

#include <format>
#include <stdexcept>

#include "graphics/shader/ShaderNames.h" //adjust the path to where yours lives
#include "graphics/shader/ShaderProgram.h"

namespace
{
	std::string_view BaseName(TextureRole role)
	{
		switch (role)
		{
			case TextureRole::Diffuse:  return ShaderNames::Textures::Diffuse;
			case TextureRole::Specular: return ShaderNames::Textures::Specular;
			case TextureRole::Normal:   return ShaderNames::Textures::Normal;
			case TextureRole::Height:   return ShaderNames::Textures::Height;
		}
		return {};
	}

	constexpr std::size_t Index(TextureRole role) { return static_cast<std::size_t>(role); }
}

void Material::AddTexture(TextureRole role, std::shared_ptr<Texture> texture)
{
	if (!texture)
		throw std::invalid_argument("Material::AddTexture: null texture");

	const unsigned number = ++counts[Index(role)];
	slots.push_back({ std::move(texture), std::format("{}{}", BaseName(role), number) });
}

void Material::Bind(const ShaderProgram& shader) const
{
	for (std::size_t i = 0; i < slots.size(); ++i)
	{
		shader.Set(slots[i].uniform, static_cast<int>(i));
		slots[i].texture->Bind(static_cast<unsigned>(i));
	}

	shader.Set(ShaderNames::Settings::UseSpecularMapping, counts[Index(TextureRole::Specular)] > 0);
	shader.Set(ShaderNames::Settings::UseNormalMapping, counts[Index(TextureRole::Normal)] > 0);
	shader.Set(ShaderNames::Settings::UseHeightMapping, counts[Index(TextureRole::Height)] > 0);
	shader.Set(ShaderNames::Material::Specular, specular);
	shader.Set(ShaderNames::Material::Shininess, shininess);
	shader.Set(ShaderNames::Material::HeightScale, heightScale);

	glActiveTexture(GL_TEXTURE0); //leave the default unit active
}