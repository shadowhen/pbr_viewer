#pragma once

#include <glad/glad.h>

class Framebuffer
{
public:
	void init(int width, int height);
	void cleanup();
	void bind();
	void resize(int width, int height);

	GLuint getColorTexture() const;

private:
	GLuint fbo;
	GLuint rbo;

	GLuint colorTex;
};