#include "DebugDraw.h"

#include <cmath>
#include <cstddef>

#include <glm/gtc/constants.hpp>

#include "camera/Camera.h"
#include "graphics/shader/ShaderNames.h"
#include "graphics/shader/ShaderProgram.h"

#include "ScopedDepthTest.h"

DebugDraw::DebugDraw(ShaderProgram& lineShader) : shader(lineShader)
{
	glGenVertexArrays(1, &vao);
	glGenBuffers(1, &vbo);

	glBindVertexArray(vao);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);

	//Attribute locations follow vertex_layout.glsl: 0 = position, 3 = color
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
		reinterpret_cast<const void*>(offsetof(Vertex, position)));
	glEnableVertexAttribArray(3);
	glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
		reinterpret_cast<const void*>(offsetof(Vertex, color)));

	glBindVertexArray(0);
}

DebugDraw::~DebugDraw()
{
	glDeleteBuffers(1, &vbo);
	glDeleteVertexArrays(1, &vao);
}

void DebugDraw::Line(const glm::vec3& from, const glm::vec3& to, const glm::vec3& color)
{
	vertices.push_back({ from, color });
	vertices.push_back({ to, color });
}

void DebugDraw::Axes(const glm::mat4& t, float length)
{
	const glm::vec3 origin(t[3]);
	Line(origin, origin + glm::vec3(t[0]) * length, glm::vec3(1.f, 0.f, 0.f));
	Line(origin, origin + glm::vec3(t[1]) * length, glm::vec3(0.f, 1.f, 0.f));
	Line(origin, origin + glm::vec3(t[2]) * length, glm::vec3(0.f, 0.f, 1.f));
}

//Corner i has +half on an axis when the matching bit of i is set; an edge joins corners that differ in one bit.
void DebugDraw::CubeEdges(const glm::vec3(&c)[8], const glm::vec3& color)
{
	for (int i = 0; i < 8; ++i)
		for (int bit = 1; bit <= 4; bit <<= 1)
			if (!(i & bit))
				Line(c[i], c[i | bit], color);
}

void DebugDraw::Box(const glm::mat4& transform, const glm::vec3& h, const glm::vec3& color)
{
	glm::vec3 corners[8];
	for (int i = 0; i < 8; ++i)
		corners[i] = glm::vec3(transform * glm::vec4((i & 1) ? h.x : -h.x, (i & 2) ? h.y : -h.y,
			(i & 4) ? h.z : -h.z, 1.f));
	CubeEdges(corners, color);
}

void DebugDraw::Frustum(const glm::mat4& viewProjection, const glm::vec3& color)
{
	const glm::mat4 inverse = glm::inverse(viewProjection);

	glm::vec3 corners[8];
	for (int i = 0; i < 8; ++i)
	{
		const glm::vec4 ndc((i & 1) ? 1.f : -1.f, (i & 2) ? 1.f : -1.f, (i & 4) ? 1.f : -1.f, 1.f);
		const glm::vec4 world = inverse * ndc;
		corners[i] = glm::vec3(world) / world.w;
	}
	CubeEdges(corners, color);
}

void DebugDraw::Circle(const glm::vec3& center, const glm::vec3& u, const glm::vec3& v, float radius,
	const glm::vec3& color, int segments)
{
	glm::vec3 previous = center + u * radius;
	for (int i = 1; i <= segments; ++i)
	{
		const float angle = 2.f * glm::pi<float>() * static_cast<float>(i) / static_cast<float>(segments);
		const glm::vec3 point = center + (u * std::cos(angle) + v * std::sin(angle)) * radius;
		Line(previous, point, color);
		previous = point;
	}
}

void DebugDraw::Sphere(const glm::vec3& center, float radius, const glm::vec3& color, int segments)
{
	const glm::vec3 x(1.f, 0.f, 0.f), y(0.f, 1.f, 0.f), z(0.f, 0.f, 1.f);
	Circle(center, x, y, radius, color, segments);
	Circle(center, x, z, radius, color, segments);
	Circle(center, y, z, radius, color, segments);
}

void DebugDraw::Cone(const glm::vec3& apex, const glm::vec3& direction, float length, float halfAngle,
	const glm::vec3& color)
{
	const glm::vec3 d = glm::normalize(direction);
	const glm::vec3 up = std::abs(d.y) > 0.99f ? glm::vec3(0.f, 0.f, 1.f) : glm::vec3(0.f, 1.f, 0.f);
	const glm::vec3 u = glm::normalize(glm::cross(d, up));
	const glm::vec3 v = glm::cross(d, u);

	const glm::vec3 baseCenter = apex + d * length;
	const float radius = length * std::tan(halfAngle);

	Circle(baseCenter, u, v, radius, color, 24);
	for (const glm::vec3& side : { u, -u, v, -v })
		Line(apex, baseCenter + side * radius, color);
}

void DebugDraw::Flush(const Camera& camera, bool depthTest)
{
	if (vertices.empty())
		return;

	const ScopedDepthTest guard(depthTest);

	shader.Use();
	shader.Set(ShaderNames::Matrices::View, camera.View());
	shader.Set(ShaderNames::Matrices::Projection, camera.Projection());

	glBindVertexArray(vao);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(
		GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)),
		vertices.data(), GL_STREAM_DRAW); //the buffer is rewritten every frame
	glDrawArrays(GL_LINES, 0, static_cast<GLsizei>(vertices.size()));
	glBindVertexArray(0);

	vertices.clear(); //the capacity stays, so steady-state frames do not allocate
}