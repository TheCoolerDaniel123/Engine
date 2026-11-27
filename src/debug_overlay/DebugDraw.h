#pragma once

#include <vector>

#include <GL/glew.h>
#include <glm/glm.hpp>

class Camera;
class ShaderProgram;

//Immediate-mode debug lines: submit them during the frame, Flush() draws the whole batch at once.
class DebugDraw
{
	public:
		explicit DebugDraw(ShaderProgram& lineShader);
		~DebugDraw();

		DebugDraw(const DebugDraw&) = delete;
		DebugDraw& operator=(const DebugDraw&) = delete;

		void Line(const glm::vec3& from, const glm::vec3& to, const glm::vec3& color);
		void Axes(const glm::mat4& transform, float length = 1.f); //X red, Y green, Z blue
		void Box(const glm::mat4& transform, const glm::vec3& h, const glm::vec3& color);
		void Sphere(const glm::vec3& center, float radius, const glm::vec3& color, int segments = 24);
		void Cone(const glm::vec3& apex, const glm::vec3& direction, float length, float halfAngleRadians, const glm::vec3& color);
		void Frustum(const glm::mat4& viewProjection, const glm::vec3& color); //e.g. a shadow volume

		//Draws everything submitted since the previous flush, then empties the batch.
		void Flush(const Camera& camera, bool depthTest = true);

	private:
		struct Vertex
		{
			glm::vec3 position;
			glm::vec3 color;
		};

		void Circle(const glm::vec3& center, const glm::vec3& u, const glm::vec3& v, float radius, const glm::vec3& color, int segments);
		void CubeEdges(const glm::vec3(&corners)[8], const glm::vec3& color);

		ShaderProgram& shader;
		GLuint vao = 0, vbo = 0;
		std::vector<Vertex> vertices;
};