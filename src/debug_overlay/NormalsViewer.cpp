#include "NormalsViewer.h"

#include "animation/Animator.h"
#include "camera/Camera.h"
#include "graphics/model/Model.h"
#include "graphics/model/ModelUniforms.h"
#include "graphics/shader/ShaderNames.h"
#include "graphics/shader/ShaderProgram.h"

void NormalsViewer::Draw(
	const Camera& camera, const glm::mat4& modelMatrix, const Model& model,
	const Animator* animator, float length, int mask) const
{
	shader.Use();
	shader.Set(ShaderNames::Matrices::View, camera.View());
	shader.Set(ShaderNames::Matrices::Projection, camera.Projection());
	shader.Set(ShaderNames::Debug::Normals::Magnitude, length);
	shader.Set(ShaderNames::Debug::Normals::Content, mask);
	SetModelMatrix(shader, modelMatrix);

	if (animator) animator->Upload(shader);
	else shader.Set(ShaderNames::Settings::UseAnimation, false);

	model.DrawGeometry();
}