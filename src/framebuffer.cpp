#include "framebuffer.h"

#include <stdexcept>

void Framebuffer::init(int width, int height)
{
	glCreateFramebuffers(1, &fbo);
	glCreateFramebuffers(1, &rbo);

	createAttachments(width, height);

	glNamedFramebufferTexture(fbo, GL_COLOR_ATTACHMENT0, colorTex, 0);
	glNamedFramebufferTexture(rbo, GL_DEPTH_STENCIL_ATTACHMENT, depthTex, 0);

	glNamedFramebufferRenderbuffer(fbo, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, rbo);
	if (glCheckNamedFramebufferStatus(fbo, GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
		throw std::runtime_error("ERROR::FRAMEBUFFER:: Framebuffer is not complete!");
}

void Framebuffer::cleanup()
{
	glDeleteFramebuffers(1, &fbo);
	glDeleteFramebuffers(1, &rbo);
	glDeleteTextures(1, &colorTex);
	glDeleteTextures(1, &depthTex);
}

void Framebuffer::bind()
{
	glBindFramebuffer(GL_FRAMEBUFFER, fbo);
}

void Framebuffer::resize(int width, int height)
{
	// unattach textures
	glNamedFramebufferTexture(fbo, GL_COLOR_ATTACHMENT0, 0, 0);
	glNamedFramebufferTexture(rbo, GL_DEPTH_STENCIL_ATTACHMENT, 0, 0);

	glDeleteTextures(1, &colorTex);
	glDeleteTextures(1, &depthTex);

	createAttachments(width, height);

	glNamedFramebufferTexture(fbo, GL_COLOR_ATTACHMENT0, colorTex, 0);
	glNamedFramebufferTexture(rbo, GL_DEPTH_STENCIL_ATTACHMENT, depthTex, 0);
}

void Framebuffer::createAttachments(int width, int height)
{
	// color texture
	glCreateTextures(GL_TEXTURE_2D, 1, &colorTex);

	glTextureParameteri(colorTex, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTextureParameteri(colorTex, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTextureStorage2D(colorTex, 1, GL_RGBA16F, width, height);

	// depth texture
	glCreateTextures(GL_TEXTURE_2D, 1, &depthTex);
	glTextureParameteri(depthTex, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTextureParameteri(depthTex, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTextureStorage2D(depthTex, 1, GL_UNSIGNED_INT_24_8, width, height);
}

GLuint Framebuffer::getColorTexture() const
{
	return colorTex;
}
