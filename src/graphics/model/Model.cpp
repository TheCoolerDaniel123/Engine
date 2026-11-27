#include "Model.h"

#include <stdexcept>

void Model::Draw(const ShaderProgram& shader) const
{
	for (const Part& part : parts)
	{
		part.material.Bind(shader);
		part.mesh.Draw();
	}
}

void Model::DrawGeometry() const
{
	for (const Part& part : parts)
		part.mesh.Draw();
}

void Model::SetSpecular(const glm::vec3& specular, float shininess)
{
	for (Part& part : parts)
	{
		part.material.specular = specular;
		part.material.shininess = shininess;
	}
}

std::shared_ptr<const Model> Model::FromMesh(Mesh mesh, Material material)
{
	auto model = std::make_shared<Model>();
	model->AddPart(std::move(mesh), std::move(material));
	return model;
}

void Model::Validate() const
{
	if (parts.empty())
		throw std::invalid_argument("Model: no parts");
	if (bounds.IsEmpty())
		throw std::invalid_argument("Model: empty bounds");
	if (bones.size() != bindPose.size())
		throw std::invalid_argument("Model: the bind pose does not match the bones");
	if (bones.size() > kMaxBones)
		throw std::length_error(std::format("Model: {} bones, the shaders support {}", bones.size(), kMaxBones));
}