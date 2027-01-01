#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>

#include "model.h"

class Renderer
{
public:
	void init();
	void cleanup();

	void renderModel(Shader& shader, const Model& model, const glm::mat4& matrix);
	void renderScreen(Shader& shader, GLuint textureBuffer);
	void renderSkybox(Shader& shader, GLuint cubemapTexture);

private:
	void drawModel(Shader& shader, const Model& model, const glm::mat4& matrix, const std::shared_ptr<Node>& node);

	GLuint modelVertexArray;

	GLuint screenVertexArray;
	GLuint screenVertexBuffer;
	GLuint screenIndexBuffer;

	GLuint cubeVertexBuffer;
	GLuint skyboxVertexArray;
};