#include "Mesh.h"

#include <cstring>
#include <format>
#include <stdexcept>
#include <utility>
#include <vector>

namespace attr = VertexAttr;

static_assert(sizeof(glm::vec3) == 3 * sizeof(float), "glm::vec3 must be tightly packed");
static_assert(sizeof(glm::ivec4) == 4 * sizeof(int) && sizeof(glm::vec4) == 4 * sizeof(float));

namespace
{
	std::size_t Stride(attr::Mask a)
	{
		std::size_t s = 0;
		if (a & attr::Position)  s += sizeof(glm::vec3);
		if (a & attr::Normal)    s += sizeof(glm::vec3);
		if (a & attr::TexCoords) s += sizeof(glm::vec2);
		if (a & attr::Color)     s += sizeof(glm::vec3);
		if (a & attr::Tangents)  s += 2 * sizeof(glm::vec3);
		if (a & attr::Bones)     s += sizeof(glm::ivec4) + sizeof(glm::vec4);
		return s;
	}

	//Interleaves only the enabled attributes, in location order.
	std::vector<std::byte> Pack(std::span<const Vertex> vertices, attr::Mask a)
	{
		std::vector<std::byte> bytes(vertices.size() * Stride(a));
		std::byte* out = bytes.data();

		const auto put = [&out](const auto& value)
			{
				std::memcpy(out, &value, sizeof(value));
				out += sizeof(value);
			};

		for (const Vertex& v : vertices)
		{
			if (a & attr::Position)  put(v.position);
			if (a & attr::Normal)    put(v.normal);
			if (a & attr::TexCoords) put(v.uv);
			if (a & attr::Color)     put(v.color);
			if (a & attr::Tangents) { put(v.tangent); put(v.bitangent); }
			if (a & attr::Bones) { put(v.boneIds); put(v.boneWeights); }
		}
		return bytes;
	}
}

Mesh::Mesh(std::span<const Vertex> vertices, std::span<const unsigned> indices, attr::Mask attributes, GLenum drawMode):
	mode(drawMode),
	vertexCount(static_cast<GLsizei>(vertices.size())),
	indexCount(static_cast<GLsizei>(indices.size()))
{
	if (vertices.empty())
		throw std::invalid_argument("Mesh: no vertices");
	if (!(attributes & attr::Position))
		throw std::invalid_argument("Mesh: the Position attribute is required");
	for (const unsigned i : indices)
		if (i >= vertices.size())
			throw std::out_of_range(std::format("Mesh: index {} is out of range ({} vertices)", i, vertices.size()));

	const std::vector<std::byte> data = Pack(vertices, attributes);
	const GLsizei stride = static_cast<GLsizei>(Stride(attributes));

	glGenVertexArrays(1, &vao);
	glBindVertexArray(vao);

	glGenBuffers(1, &vbo);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(data.size()), data.data(), GL_STATIC_DRAW);

	if (!indices.empty())
	{
		glGenBuffers(1, &ebo);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo); //this binding is stored in the VAO
		glBufferData(
			GL_ELEMENT_ARRAY_BUFFER,
			static_cast<GLsizeiptr>(indices.size_bytes()),
			indices.data(), GL_STATIC_DRAW);
	}

	std::size_t offset = 0;
	const auto floats = [&](GLuint location, GLint components)
		{
			glEnableVertexAttribArray(location);
			glVertexAttribPointer(location, components, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<const void*>(offset));
			offset += components * sizeof(float);
		};

	if (attributes & attr::Position)  floats(0, 3);
	if (attributes & attr::Normal)    floats(1, 3);
	if (attributes & attr::TexCoords) floats(2, 2);
	if (attributes & attr::Color)     floats(3, 3);
	if (attributes & attr::Tangents) { floats(4, 3); floats(5, 3); }
	if (attributes & attr::Bones)
	{
		glEnableVertexAttribArray(6);
		glVertexAttribIPointer(6, 4, GL_INT, stride, reinterpret_cast<const void*>(offset)); //integer attribute
		offset += 4 * sizeof(int);
		floats(7, 4);
	}

	glBindVertexArray(0);
}

Mesh::~Mesh() { Release(); }

Mesh::Mesh(Mesh&& o) noexcept :
	vao(std::exchange(o.vao, 0)),
	vbo(std::exchange(o.vbo, 0)),
	ebo(std::exchange(o.ebo, 0)),
	mode(o.mode),
	vertexCount(o.vertexCount),
	indexCount(o.indexCount) {}

Mesh& Mesh::operator=(Mesh&& o) noexcept
{
	if (this != &o)
	{
		Release();
		vao = std::exchange(o.vao, 0);
		vbo = std::exchange(o.vbo, 0);
		ebo = std::exchange(o.ebo, 0);
		mode = o.mode;
		vertexCount = o.vertexCount;
		indexCount = o.indexCount;
	}
	return *this;
}

void Mesh::Release() noexcept
{
	glDeleteBuffers(1, &vbo); //name 0 is silently ignored by OpenGL
	glDeleteBuffers(1, &ebo);
	glDeleteVertexArrays(1, &vao);
	vao = vbo = ebo = 0;
}

void Mesh::Draw() const
{
	glBindVertexArray(vao);
	if (indexCount > 0)
		glDrawElements(mode, indexCount, GL_UNSIGNED_INT, nullptr);
	else
		glDrawArrays(mode, 0, vertexCount);
	glBindVertexArray(0);
}