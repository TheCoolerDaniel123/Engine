#pragma once

#include <glm/glm.hpp>

class Animator;
class Camera;
class Model;
class ShaderProgram;

//Draws the normals, tangents and bitangents of a model as colored lines (a geometry shader builds them).
class NormalsViewer
{
	public:
		explicit NormalsViewer(ShaderProgram& lineShader) : shader(lineShader) {}

		//mask: 1 normals (blue), 2 tangents (red), 4 bitangents (green)
		void Draw(
			const Camera& camera, const glm::mat4& modelMatrix, const Model& model,
			const Animator* animator, float length = 0.2f, int mask = 7) const;

	private:
		ShaderProgram& shader;
};