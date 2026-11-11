#include "Primitives.h"

#include <vector>

Mesh Primitives::Quad(float s)
{
	const auto make = [](float x, float y, float u, float v)
		{
			Vertex vertex;
			vertex.position = { x, y, 0.f };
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

	return Mesh(vertices, indices, VertexAttr::Position | VertexAttr::TexCoords);
}