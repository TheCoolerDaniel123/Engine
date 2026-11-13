#include "Texture.h"

#include <format>
#include <stdexcept>
#include <vector>

#include <stb/stb_image.h>

namespace
{
	namespace fs = std::filesystem;

	struct Image
	{
		unsigned char* data = nullptr;
		int width = 0, height = 0, channels = 0;

		Image(const fs::path& path, bool flip)
		{
			//stb flip flag is global, so it is set explicitly for every load
			stbi_set_flip_vertically_on_load(flip);
			data = stbi_load(path.string().c_str(), &width, &height, &channels, 0);
			if (!data)
				throw std::runtime_error(
					std::format("Failed to load texture '{}': {}",
					path.string(), stbi_failure_reason()));
		}
		~Image() { stbi_image_free(data); }

		Image(const Image&) = delete;
		Image& operator=(const Image&) = delete;
		Image(Image&& o) noexcept:
			data(o.data), width(o.width), height(o.height), channels(o.channels) { o.data = nullptr; }
		Image& operator=(Image&&) = delete;
	};

	void Upload(GLenum target, const Image& img, bool srgb, const fs::path& path)
	{
		GLenum format, internal;
		switch (img.channels)
		{
			case 1: format = GL_RED;  internal = GL_R8;  break;
			case 2: format = GL_RG;   internal = GL_RG8; break;
			case 3: format = GL_RGB;  internal = srgb ? GL_SRGB8 : GL_RGB8; break;
			case 4: format = GL_RGBA; internal = srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8; break;
			default:
				throw std::runtime_error(
					std::format("Unsupported channel count {} in '{}'",
					img.channels, path.string()));
		}

		glPixelStorei(GL_UNPACK_ALIGNMENT, 1); //rows are tightly packed, width is not always a multiple of 4
		glTexImage2D(target, 0, internal, img.width, img.height, 0, format, GL_UNSIGNED_BYTE, img.data);
	}
}

Texture Texture::Load2D(const fs::path& path, const Texture2DParams& p)
{
	const Image img(path, p.flipVertically);   // nothing on the GPU is created until the file is decoded

	GLuint id = 0;
	glGenTextures(1, &id);
	glBindTexture(GL_TEXTURE_2D, id);

	try { Upload(GL_TEXTURE_2D, img, p.srgb, path); }
	catch (...) { glDeleteTextures(1, &id); throw; }

	if (p.mipmaps) glGenerateMipmap(GL_TEXTURE_2D);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, p.wrap);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, p.wrap);

	//mipmap filters are invalid without mipmaps
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, p.mipmaps ? p.minFilter : GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, p.magFilter);

	return Texture(id, GL_TEXTURE_2D, img.width, img.height);
}

Texture Texture::LoadCube(const std::array<fs::path, 6>& faces, bool srgb)
{
	std::vector<Image> images;
	images.reserve(6);
	for (const auto& face : faces)
		images.emplace_back(face, false); //cube maps are never flipped

	GLuint id = 0;
	glGenTextures(1, &id);
	glBindTexture(GL_TEXTURE_CUBE_MAP, id);

	try
	{
		for (unsigned i = 0; i < 6; ++i)
			Upload(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, images[i], srgb, faces[i]);
	}
	catch (...) { glDeleteTextures(1, &id); throw; }

	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

	return Texture(id, GL_TEXTURE_CUBE_MAP, images[0].width, images[0].height);
}

Texture::~Texture() { glDeleteTextures(1, &id); } //id == 0 is ignored by OpenGL

Texture::Texture(Texture&& o) noexcept
	: id(o.id), target(o.target), width(o.width), height(o.height) { o.id = 0; }

Texture& Texture::operator=(Texture&& o) noexcept
{
	if (this != &o)
	{
		glDeleteTextures(1, &id);
		id = o.id; target = o.target; width = o.width; height = o.height;
		o.id = 0;
	}
	return *this;
}

void Texture::Bind(unsigned unit) const
{
	glActiveTexture(GL_TEXTURE0 + unit);
	glBindTexture(target, id);
}