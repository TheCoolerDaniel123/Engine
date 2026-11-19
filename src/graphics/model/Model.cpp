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