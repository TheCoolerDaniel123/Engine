#include "Model.h"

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

std::shared_ptr<const Model> Model::Single(Mesh mesh, Material material)
{
	auto model = std::make_shared<Model>();
	model->AddPart(std::move(mesh), std::move(material));
	return model;
}