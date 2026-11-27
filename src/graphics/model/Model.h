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

		//The shader must already be in use
		void Draw(const ShaderProgram& shader) const;
		void DrawGeometry() const;

		//Filled by ModelLoader before the model is shared;
		//it is immutable afterwards (only handed out as shared_ptr<const Model>)
		void SetBones(BoneMap map) { bones = std::move(map); }
		void SetBounds(const Aabb& newBounds) { bounds = newBounds; }
		void SetBindPose(std::vector<glm::mat4> matrices) { bindPose = std::move(matrices); }
		void SetSpecular(const glm::vec3& specular, float shininess);

		void Validate() const;

		const BoneMap& Bones() const { return bones; }
		const Aabb& Bounds() const { return bounds; }
		const std::vector<glm::mat4>& BindPose() const { return bindPose; } //global bind transform x offset, indexed by bone id
		
		bool IsSkinned() const { return !bones.empty(); }

		static std::shared_ptr<const Model> FromMesh(Mesh mesh, Material material);

	private:
		std::vector<Part> parts;
		BoneMap bones; //Empty for a model without a skeleton.
		std::vector<glm::mat4> bindPose;

		Aabb bounds;
};