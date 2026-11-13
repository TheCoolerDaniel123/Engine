#pragma once

#include <array>
#include <filesystem>

#include <GL/glew.h>

struct Texture2DParams
{
	bool flipVertically = false;
	bool srgb = false; //true for color (diffuse) maps when the shader does gamma correction
	bool mipmaps = true;
	GLint minFilter = GL_LINEAR_MIPMAP_LINEAR;
	GLint magFilter = GL_LINEAR;
	GLint wrap = GL_REPEAT; //use GL_CLAMP_TO_EDGE for transparent sprites
};

class Texture
{
	public:
		//Both throw std::runtime_error (with the file path) on any failure.
		static Texture Load2D(const std::filesystem::path& path, const Texture2DParams& params = {});

		//Faces order: +X, -X, +Y, -Y, +Z, -Z
		static Texture LoadCube(const std::array<std::filesystem::path, 6>& faces, bool srgb = false);

		~Texture();

		Texture(const Texture&) = delete;
		Texture& operator=(const Texture&) = delete;
		Texture(Texture&& other) noexcept;
		Texture& operator=(Texture&& other) noexcept;

		void Bind(unsigned unit) const; //activates GL_TEXTURE0 + unit and binds

		GLuint Id() const { return id; }
		GLenum Target() const { return target; }
		int Width() const { return width; }
		int Height() const { return height; }

	private:
		Texture(GLuint id, GLenum target, int width, int height)
			: id(id), target(target), width(width), height(height) {}

		GLuint id = 0;
		GLenum target = GL_TEXTURE_2D;
		int width = 0, height = 0;
};

