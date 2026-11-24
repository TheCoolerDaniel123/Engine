#include "NormalsViewer.h"

#include "camera/Camera.h"
#include "objects/SceneObject.h"
#include "graphics/shader/ShaderNames.h"
#include "graphics/shader/ShaderProgram.h"

void NormalsViewer::Draw(const Camera& camera, const SceneObject& object, float length, int mask) const
{
	shader.Use();
	shader.Set(ShaderNames::Matrices::View, camera.View());
	shader.Set(ShaderNames::Matrices::Projection, camera.Projection());
	shader.Set(ShaderNames::Debug::Normals::Magnitude, length);
	shader.Set(ShaderNames::Debug::Normals::Content, mask);
	object.DrawGeometry(shader);
}