#include "framebuffer.h"

#include <stdexcept>

void Framebuffer::init(int width, int height)
{
	glCreateFramebuffers(1, &fbo);
	glCreateRenderbuffers(1, &rbo);

	// allocate texture for color
	glCreateTextures(GL_TEXTURE_2D, 1, &colorTex);
	glTextureStorage2D(colorTex, 1, GL_RGBA16F, width, height);
	glTextureParameteri(colorTex, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTextureParameteri(colorTex, GL_TEXTURE_MIN_FILTER, GL_LINEAR);

	// attach color texture to framebuffer
	glNamedFramebufferTexture(fbo, GL_COLOR_ATTACHMENT0, colorTex, 0);

	// allocate and attach render buffer to framebuffer
	glNamedRenderbufferStorage(rbo, GL_DEPTH24_STENCIL8, width, height);
	glNamedFramebufferRenderbuffer(fbo, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, rbo);
	
	if (glCheckNamedFramebufferStatus(fbo, GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
		throw std::runtime_error("ERROR::FRAMEBUFFER:: Framebuffer is not complete!");
}

void Framebuffer::cleanup()
{
	glDeleteFramebuffers(1, &fbo);
	glDeleteRenderbuffers(1, &rbo);
	glDeleteTextures(1, &colorTex);
}

void Framebuffer::bind()
{
	glBindFramebuffer(GL_FRAMEBUFFER, fbo);
}

void Framebuffer::resize(int width, int height)
{
	// unattach from framebuffer
	glNamedFramebufferTexture(fbo, GL_COLOR_ATTACHMENT0, 0, 0);
	glNamedFramebufferRenderbuffer(fbo, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, 0);

	// destroy resources
	glDeleteRenderbuffers(1, &rbo);
	glDeleteTextures(1, &colorTex);
	
	// allocate texture for color
	glCreateTextures(GL_TEXTURE_2D, 1, &colorTex);
	glTextureStorage2D(colorTex, 1, GL_RGBA16F, width, height);
	glTextureParameteri(colorTex, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTextureParameteri(colorTex, GL_TEXTURE_MIN_FILTER, GL_LINEAR);

	// attach color texture to framebuffer
	glNamedFramebufferTexture(fbo, GL_COLOR_ATTACHMENT0, colorTex, 0);

	// allocate and attach render buffer to framebuffer
	glCreateRenderbuffers(1, &rbo);
	glNamedRenderbufferStorage(rbo, GL_DEPTH24_STENCIL8, width, height);
	glNamedFramebufferRenderbuffer(fbo, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, rbo);

	if (glCheckNamedFramebufferStatus(fbo, GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
		throw std::runtime_error("ERROR::FRAMEBUFFER:: Framebuffer is not complete!");
}

GLuint Framebuffer::getColorTexture() const
{
	return colorTex;
}
