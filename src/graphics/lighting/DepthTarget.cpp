#include "DepthTarget.h"

#include <format>
#include <stdexcept>
#include <utility>

DepthTarget::DepthTarget(Kind k, int s) : kind(k), size(s)
{
	const GLenum target = kind == Kind::Cube ? GL_TEXTURE_CUBE_MAP : GL_TEXTURE_2D;

	glGenTextures(1, &texture);
	glBindTexture(target, texture);

	if (kind == Kind::Cube)
	{
		for (unsigned face = 0; face < 6; ++face)
			glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, 0, GL_DEPTH_COMPONENT32F, size, size, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
		glTexParameteri(target, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(target, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glTexParameteri(target, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
	}
	else
	{
		glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32F, size, size, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
		const float border[] = { 1.f, 1.f, 1.f, 1.f }; //outside the light frustum: not in shadow
		glTexParameteri(target, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
		glTexParameteri(target, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
		glTexParameterfv(target, GL_TEXTURE_BORDER_COLOR, border);
	}
	glTexParameteri(target, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(target, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glBindTexture(target, 0);

	glGenFramebuffers(1, &fbo);
	glBindFramebuffer(GL_FRAMEBUFFER, fbo);
	glFramebufferTexture(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, texture, 0); //a cube map is attached as layered
	glDrawBuffer(GL_NONE);
	glReadBuffer(GL_NONE);
	const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);

	if (status != GL_FRAMEBUFFER_COMPLETE)
	{
		Release();
		throw std::runtime_error(std::format("Shadow framebuffer is incomplete (status 0x{:X})", status));
	}
}

DepthTarget::~DepthTarget() { Release(); }

DepthTarget::DepthTarget(DepthTarget&& o) noexcept:
	fbo(std::exchange(o.fbo, 0)), texture(std::exchange(o.texture, 0)), kind(o.kind), size(o.size) {}

DepthTarget& DepthTarget::operator=(DepthTarget&& o) noexcept
{
	if (this != &o)
	{
		Release();
		fbo = std::exchange(o.fbo, 0);
		texture = std::exchange(o.texture, 0);
		kind = o.kind;
		size = o.size;
	}
	return *this;
}

void DepthTarget::Release() noexcept
{
	glDeleteFramebuffers(1, &fbo); //0 is ignored by OpenGL
	glDeleteTextures(1, &texture);
	fbo = texture = 0;
}

void DepthTarget::BindForWrite() const
{
	glBindFramebuffer(GL_FRAMEBUFFER, fbo);
	glViewport(0, 0, size, size);
	const float one = 1.f;
	glClearBufferfv(GL_DEPTH, 0, &one); //clears every layer of the attachment, independent of glClearDepth
}

void DepthTarget::BindTexture(unsigned unit) const
{
	glActiveTexture(GL_TEXTURE0 + unit);
	glBindTexture(kind == Kind::Cube ? GL_TEXTURE_CUBE_MAP : GL_TEXTURE_2D, texture);
}