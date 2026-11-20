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

Mesh Primitives::SkyboxCube()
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

Mesh Primitives::Box(const glm::vec3& h)
{
	//Right-handed per face: cross(tangent, bitangent) == normal, U runs along the tangent, V along the bitangent
	struct Face { glm::vec3 normal, tangent, bitangent; };
	static const Face faces[6] = {
		{ {  0.f,  0.f,  1.f }, {  1.f,  0.f,  0.f }, { 0.f, 1.f,  0.f } },   // +Z
		{ {  0.f,  0.f, -1.f }, { -1.f,  0.f,  0.f }, { 0.f, 1.f,  0.f } },   // -Z
		{ {  1.f,  0.f,  0.f }, {  0.f,  0.f, -1.f }, { 0.f, 1.f,  0.f } },   // +X
		{ { -1.f,  0.f,  0.f }, {  0.f,  0.f,  1.f }, { 0.f, 1.f,  0.f } },   // -X
		{ {  0.f,  1.f,  0.f }, {  1.f,  0.f,  0.f }, { 0.f, 0.f, -1.f } },   // +Y
		{ {  0.f, -1.f,  0.f }, {  1.f,  0.f,  0.f }, { 0.f, 0.f,  1.f } },   // -Y
	};
	constexpr float corners[4][2] = { { 0.f, 0.f }, { 1.f, 0.f }, { 1.f, 1.f }, { 0.f, 1.f } };

	std::vector<Vertex> vertices;
	std::vector<unsigned> indices;
	vertices.reserve(24);
	indices.reserve(36);

	for (const Face& f : faces)
	{
		const unsigned first = static_cast<unsigned>(vertices.size());
		for (const auto& c : corners)
		{
			Vertex v;
			v.position = (f.normal + f.tangent * (2.f * c[0] - 1.f) + f.bitangent * (2.f * c[1] - 1.f)) * h;
			v.normal = f.normal;
			v.tangent = f.tangent;
			v.bitangent = f.bitangent;
			v.uv = { c[0], c[1] };
			vertices.push_back(v);
		}
		indices.insert(indices.end(), { first, first + 1, first + 2, first, first + 2, first + 3 });
	}

	return Mesh(vertices, indices, VertexAttr::Position | VertexAttr::Normal | VertexAttr::TexCoords | VertexAttr::Tangents);
}