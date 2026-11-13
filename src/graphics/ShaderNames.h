#pragma once

#include <string_view>

namespace ShaderNames
{
	namespace Matrices
	{
		inline constexpr std::string_view Model      = "model";
		inline constexpr std::string_view View       = "view";
		inline constexpr std::string_view Projection = "projection";
	}
	
	namespace Textures
	{
		inline constexpr std::string_view Diffuse  = "texture_diffuse";
		inline constexpr std::string_view Specular = "texture_specular";
		inline constexpr std::string_view Normal   = "texture_normal";
		inline constexpr std::string_view Height   = "texture_height";
	}

	namespace Material
	{
		inline constexpr std::string_view Specular  = "m_specular";
		inline constexpr std::string_view Shininess = "m_shininess";
	}

	namespace Settings
	{
		inline constexpr std::string_view UseSpecularMapping = "has_spec";
		inline constexpr std::string_view UseNormalMapping   = "has_norm";
	}
}