#pragma once

#include <vector>
#include <utility>

#include "Skeleton.h"
#include "core/Aabb.h"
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
			bounds.Extend(mesh.Bounds());
			parts.push_back({ std::move(mesh), std::move(material) });
		}

		//The shader must already be in use.
		void Draw(const ShaderProgram& shader) const;
		void DrawGeometry() const;

		void SetSpecular(const glm::vec3& specular, float shininess);

		const BoneMap& Bones() const { return bones; }
		void SetBones(BoneMap map) { bones = std::move(map); }

		//Of all parts, in the space the model is drawn in (before the Visual's transform): the vertices as stored
		//for a static model, skinned in the bind pose for a skinned one. Animation can move parts outside of it
		const Aabb& Bounds() const { return bounds; }
		void SetBounds(const Aabb& newBounds) { bounds = newBounds; }

		bool IsAnimated() const { return !bones.empty(); }

		static std::shared_ptr<const Model> Single(Mesh mesh, Material material);

	private:
		std::vector<Part> parts;
		BoneMap bones; //Empty for a model without a skeleton.

		Aabb bounds;
};