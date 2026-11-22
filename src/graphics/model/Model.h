#pragma once

#include <vector>
#include <utility>
#include "Skeleton.h"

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

		const BoneMap& Bones() const { return bones; }
		bool IsAnimated() const { return !bones.empty(); }
		void SetBones(BoneMap map) { bones = std::move(map); }

		static std::shared_ptr<const Model> Single(Mesh mesh, Material material);

	private:
		std::vector<Part> parts;
		BoneMap bones; //Empty for a model without a skeleton.
};