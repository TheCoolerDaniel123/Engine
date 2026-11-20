#pragma once

#include <string_view>

namespace ShaderNames
{
	namespace Matrices
	{
		inline constexpr std::string_view Model      = "model";
		inline constexpr std::string_view View       = "view";
		inline constexpr std::string_view Projection = "projection";
		inline constexpr std::string_view Normal     = "normalMatrix";

		inline constexpr std::string_view GeneralLightSpace    = "lightSpaceMatrix"; 
		inline constexpr std::string_view DirLightSpace        = "d_lightSpaceMatrix";
		inline constexpr std::string_view SpotLightSpaceArray  = "s_lightSpaceMatrices";
		inline constexpr std::string_view PointLightSpaceArray = "shadowMatrices";
		inline constexpr std::string_view BonesArray           = "finalBonesMatrices";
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
		inline constexpr std::string_view Specular    = "m_specular";
		inline constexpr std::string_view Shininess   = "m_shininess";
		inline constexpr std::string_view HeightScale = "m_heightScale";
	}

	namespace Settings
	{
		inline constexpr std::string_view UseSpecularMapping = "has_spec";
		inline constexpr std::string_view UseNormalMapping   = "has_norm";
		inline constexpr std::string_view UseHeightMapping   = "has_height";
		inline constexpr std::string_view UseAnimation       = "has_anim";
		inline constexpr std::string_view UseShadows         = "has_shadow";
		inline constexpr std::string_view UseLighting        = "has_lighting";
	}

	namespace Lighting
	{
		namespace Uniforms
		{
			inline constexpr std::string_view DirLight        = "dirLight"; 
			inline constexpr std::string_view PointLights     = "pointLights";
			inline constexpr std::string_view SpotLights      = "spotLights";

			inline constexpr std::string_view PointLightCount = "numPointLights";
			inline constexpr std::string_view SpotLightCount  = "numSpotLights";

			inline constexpr std::string_view ViewPos         = "viewPos";
		}
		
		namespace Properties
		{
			inline constexpr std::string_view Direction   = "direction";
			inline constexpr std::string_view Position    = "position";
			inline constexpr std::string_view Ambient     = "ambient";
			inline constexpr std::string_view Diffuse     = "diffuse";
			inline constexpr std::string_view Specular    = "specular";
			inline constexpr std::string_view Constant    = "constant";
			inline constexpr std::string_view Linear      = "linear";
			inline constexpr std::string_view Quadratic   = "quadratic";
			inline constexpr std::string_view CutOff      = "cutOff";
			inline constexpr std::string_view OuterCutOff = "outerCutOff";
		}
	}

	namespace Shadows
	{
		inline constexpr std::string_view DepthBias = "depth_bias";

		inline constexpr std::string_view DirLightMap         = "DirLight_depthMap";
		inline constexpr std::string_view PointLightMapsArray = "PointLight_depthMaps";
		inline constexpr std::string_view SpotLightMapsArray  = "SpotLight_depthMaps";

		inline constexpr std::string_view LightCasterPos          = "lightPos";
		inline constexpr std::string_view LightCasterDir          = "lightDir";
		inline constexpr std::string_view PointShadowProjFarPlane = "p_far_plane";
	}

	namespace Debug
	{
		namespace Normals
		{
			inline constexpr std::string_view Magnitude = "magnitude";
			inline constexpr std::string_view Content   = "bitmask"; //1 - normals, 2 - tangents, 4 - bitangents
		}

		namespace DepthMaps
		{
			inline constexpr std::string_view DrawingRect          = "rect";
			inline constexpr std::string_view IsPersective         = "perspective";
			inline constexpr std::string_view PerspectiveNearPlane = "nearPlane";
			inline constexpr std::string_view PerspectiveFarPlane  = "farPlane";
			inline constexpr std::string_view DepthMap             = "depthMap";
			inline constexpr std::string_view CubeFace             = "face";
		}
	}
}