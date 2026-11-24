#pragma once

#include <cstddef>
#include <span>
#include <utility>

#include <GL/glew.h>

#include "Vertex.h"
#include "core/Aabb.h"

class Mesh
{
	public:
		//Empty indices -> glDrawArrays. Throws std::invalid_argument / std::out_of_range on bad input.
		Mesh(std::span<const Vertex> vertices,
			std::span<const unsigned> indices,
			VertexAttr::Mask attributes,
			GLenum mode = GL_TRIANGLES);

		Mesh(const Mesh&) = delete;
		Mesh& operator=(const Mesh&) = delete;

		Mesh(Mesh&&) noexcept = default;
		Mesh& operator=(Mesh&&) noexcept = default;

		const Aabb& Bounds() const { return bounds; }  //not skinned: for skinned models use Model::Bounds()

		void Draw() const;

	private:
		struct GlBuffers
		{
			GLuint vao = 0, vbo = 0, ebo = 0;

			GlBuffers() = default;
			~GlBuffers() { Release(); }

			GlBuffers(const GlBuffers&) = delete;
			GlBuffers& operator=(const GlBuffers&) = delete;

			GlBuffers(GlBuffers&& other) noexcept:
				vao(std::exchange(other.vao, 0)), vbo(std::exchange(other.vbo, 0)), ebo(std::exchange(other.ebo, 0)) {}

			GlBuffers& operator=(GlBuffers&& other) noexcept;

			void Release() noexcept;
		};

		GlBuffers gl;
		GLenum mode;
		GLsizei vertexCount = 0, indexCount = 0;

		Aabb bounds;
};