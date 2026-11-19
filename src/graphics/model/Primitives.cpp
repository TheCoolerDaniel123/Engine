#include "Primitives.h"

#include <vector>

Mesh Primitives::Quad(float s)
{
	const auto make = [](float x, float y, float u, float v)
		{
			Vertex vertex;
			vertex.position = { x, y, 0.f };
			vertex.normal = { 0.f, 0.f, 1.f };
			vertex.uv = { u, v };
			return vertex;
		};

	const std::vector<Vertex> vertices = {
		make(-s,  s, 0.f, 1.f),
		make(-s, -s, 0.f, 0.f),
		make(s, -s, 1.f, 0.f),
		make(s,  s, 1.f, 1.f),
	};
	const std::vector<unsigned> indices = { 0, 1, 2, 0, 2, 3 };

	return Mesh(vertices, indices, VertexAttr::Position | VertexAttr::Normal | VertexAttr::TexCoords);
}

Mesh Primitives::UnitCube()
{
	const glm::vec3 corners[8] = {
		{-1, -1, -1}, { 1, -1, -1}, { 1,  1, -1}, {-1,  1, -1},
		{-1, -1,  1}, { 1, -1,  1}, { 1,  1,  1}, {-1,  1,  1},
	};

	std::vector<Vertex> vertices(8);
	for (int i = 0; i < 8; ++i)
		vertices[i].position = corners[i];

	const std::vector<unsigned> indices = {
		0, 3, 2,  0, 2, 1, //-Z
		4, 5, 6,  4, 6, 7, //+Z
		0, 4, 7,  0, 7, 3, //-X
		1, 2, 6,  1, 6, 5, //+X
		0, 1, 5,  0, 5, 4, //-Y
		3, 7, 6,  3, 6, 2, //+Y
	};

	return Mesh(vertices, indices, VertexAttr::Position);
}