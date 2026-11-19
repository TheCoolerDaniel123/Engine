#pragma once

#include <vector>

#include "Material.h"
#include "Mesh.h"

class ShaderProgram;

class Model
{
	public:
		struct Part
		{
			Mesh mesh;
			Material material;
		};

		void AddPart(Mesh mesh, Material material)
		{
			parts.push_back({ std::move(mesh), std::move(material) });
		}

		//The shader must already be in use.
		void Draw(const ShaderProgram& shader) const;
		void DrawGeometry() const;

		void SetSpecular(const glm::vec3& specular, float shininess);

	private:
		std::vector<Part> parts;
};