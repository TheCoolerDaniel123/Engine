#include "objects/SceneObject.h"

#include <utility>
#include <cmath>

#include <glm/gtc/matrix_transform.hpp>

#include "graphics/model/Model.h"
#include "graphics/model/ModelUniforms.h"
#include "graphics/shader/ShaderNames.h"
#include "graphics/shader/ShaderProgram.h"

SceneObject::SceneObject(PhysicsWorld& world, Desc desc):
	position(desc.position), rotation(desc.rotation), visual(std::move(desc.visual))
{
	if (!desc.body) return;

	body.emplace(world, *desc.body, position, rotation);
	body->Native().setUserPointer(this); //always a SceneObject*, see FromBody
	body->Native().setUserIndex(kSceneObjectTag);
}

glm::vec3 SceneObject::Position() const { return body ? body->Position() : position; }
glm::quat SceneObject::Rotation() const { return body ? body->Rotation() : rotation; }

glm::mat4 SceneObject::PoseMatrix() const
{
	if (body) return body->Matrix();
	return glm::translate(glm::mat4(1.f), position) * glm::mat4_cast(rotation);
}

glm::mat4 SceneObject::ModelMatrix() const
{
	return PoseMatrix()
		* glm::translate(glm::mat4(1.f), visual.offset)
		* glm::mat4_cast(visual.rotation)
		* glm::scale(glm::mat4(1.f), visual.scale);
}

void SceneObject::Teleport(const glm::vec3& p, const glm::quat& r)
{
	if (body) body->SetTransform(p, r);
	else { position = p; rotation = r; }
}

void SceneObject::Move(const glm::vec3& p, const glm::quat& r)
{
	if (body) body->MoveKinematic(p, r); //throws unless the body is kinematic
	else { position = p; rotation = r; }
}

void SceneObject::UploadPose(const ShaderProgram& shader) const
{
	if (visual.model->IsSkinned())
	{
		//the same two uploads as Animator::Upload, with the bind pose instead of the animated one
		shader.Set(ShaderNames::Settings::UseSkinning, true);
		shader.Set(ShaderNames::Matrices::BonesArray, std::span<const glm::mat4>(visual.model->BindPose()));
	}
	else
		shader.Set(ShaderNames::Settings::UseSkinning, false);
}

void SceneObject::Draw(const ShaderProgram& shader) const
{
	if (!visual.model) return;
	SetModelMatrix(shader, ModelMatrix());
	UploadPose(shader);
	visual.model->Draw(shader);
}

void SceneObject::DrawGeometry(const ShaderProgram& shader) const
{
	if (!visual.model) return;
	SetModelMatrix(shader, ModelMatrix());
	UploadPose(shader);
	visual.model->DrawGeometry();
}

float SceneObject::HeadingDegrees() const
{
	const glm::vec3 forward = Rotation() * glm::vec3(0.f, 0.f, -1.f);
	return glm::degrees(std::atan2(forward.z, forward.x));
}