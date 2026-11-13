#pragma once

#include <cstddef>
#include <span>

#include <GL/glew.h>

#include "graphics/Vertex.h"

class Mesh
{
	public:
		//Empty indices -> glDrawArrays. Throws std::invalid_argument / std::out_of_range on bad input.
		Mesh(std::span<const Vertex> vertices,
			std::span<const unsigned> indices,
			VertexAttr::Mask attributes,
			GLenum mode = GL_TRIANGLES);
		~Mesh();

		Mesh(const Mesh&) = delete;
		Mesh& operator=(const Mesh&) = delete;
		Mesh(Mesh&& other) noexcept;
		Mesh& operator=(Mesh&& other) noexcept;

		void Draw() const;

	private:
		void Release() noexcept;

		GLuint vao = 0, vbo = 0, ebo = 0;
		GLenum mode;
		GLsizei vertexCount = 0, indexCount = 0;
};