#pragma once

#include <glm/glm.hpp>

#include "graphics/shader/ShaderNames.h"
#include "graphics/shader/ShaderProgram.h"

//The vertex shader needs both: model for positions, normalMatrix for normals.
inline void SetModelMatrix(const ShaderProgram& shader, const glm::mat4& model)
{
	shader.Set(ShaderNames::Matrices::Model, model);
	shader.Set(ShaderNames::Matrices::Normal, glm::mat3(glm::transpose(glm::inverse(model))));
}