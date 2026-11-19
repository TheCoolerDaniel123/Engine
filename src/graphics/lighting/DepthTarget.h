#pragma once

#include <GL/glew.h>

class DepthTarget
{
	public:
		enum class Kind { Planar, Cube };

		DepthTarget(Kind kind, int size); //Throws std::runtime_error if the framebuffer is incomplete.
		~DepthTarget();

		DepthTarget(const DepthTarget&) = delete;
		DepthTarget& operator=(const DepthTarget&) = delete;
		DepthTarget(DepthTarget&& other) noexcept;
		DepthTarget& operator=(DepthTarget&& other) noexcept;

		void BindForWrite() const; //binds the FBO, sets the viewport, clears depth
		void BindTexture(unsigned unit) const;

		Kind GetKind() const { return kind; }

	private:
		void Release() noexcept;

		GLuint fbo = 0, texture = 0;
		Kind kind;
		int size;
};