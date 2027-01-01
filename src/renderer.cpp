#include "renderer.h"
#include "renderer.h"

void Renderer::init()
{
	// model vertex array
	{
		glCreateVertexArrays(1, &modelVertexArray);
		
		const unsigned int positionAttrib = 0, 
			normalAttrib = 1, 
			textureAttrib = 2, 
			tangentAttrib = 3;

		// position
		glEnableVertexArrayAttrib(modelVertexArray, positionAttrib);
		glVertexArrayAttribFormat(modelVertexArray, positionAttrib, 3, GL_FLOAT, GL_FALSE, 0);
		glVertexArrayAttribBinding(modelVertexArray, positionAttrib, 0);

		// normal
		glEnableVertexArrayAttrib(modelVertexArray, normalAttrib);
		glVertexArrayAttribFormat(modelVertexArray, normalAttrib, 3, GL_FLOAT, GL_FALSE, offsetof(Vertex, normal));
		glVertexArrayAttribBinding(modelVertexArray, normalAttrib, 0);

		// texture coordinates
		glEnableVertexArrayAttrib(modelVertexArray, textureAttrib);
		glVertexArrayAttribFormat(modelVertexArray, textureAttrib, 2, GL_FLOAT, GL_FALSE, offsetof(Vertex, texCoords));
		glVertexArrayAttribBinding(modelVertexArray, textureAttrib, 0);

		// tangent
		glEnableVertexArrayAttrib(modelVertexArray, tangentAttrib);
		glVertexArrayAttribFormat(modelVertexArray, tangentAttrib, 3, GL_FLOAT, GL_FALSE, offsetof(Vertex, tangent));
		glVertexArrayAttribBinding(modelVertexArray, tangentAttrib, 0);
	}

	// screen
	{
		const float screenVertices[] = {
			// position       texture coordinates
			-1.0f,  1.0f,     0.0f, 1.0f, // top-left
			-1.0f, -1.0f,     0.0f, 0.0f, // bottom-left
			 1.0f, -1.0f,     1.0f, 0.0f, // bottom-right
			 1.0f,  1.0f,     1.0f, 1.0f, // top-right
		};

		const unsigned int screenIndices[] = {
			0, 1, 2,
			0, 2, 3
		};

		const unsigned int positionAttrib = 0,
			textureAttrib = 1;

		glCreateVertexArrays(1, &screenVertexArray);

		// position
		glEnableVertexArrayAttrib(screenVertexArray, positionAttrib);
		glVertexArrayAttribFormat(screenVertexArray, positionAttrib, 2, GL_FLOAT, GL_FALSE, 0);
		glVertexArrayAttribBinding(screenVertexArray, positionAttrib, 0);

		// texture coordinates
		glEnableVertexArrayAttrib(screenVertexArray, textureAttrib);
		glVertexArrayAttribFormat(screenVertexArray, textureAttrib, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float));
		glVertexArrayAttribBinding(screenVertexArray, textureAttrib, 0);

		glCreateBuffers(1, &screenVertexBuffer);
		glCreateBuffers(1, &screenIndexBuffer);

		glNamedBufferStorage(screenVertexBuffer, sizeof(screenVertices), screenVertices, 0);
		glNamedBufferStorage(screenIndexBuffer, sizeof(screenIndices), screenIndices, 0);

		glVertexArrayVertexBuffer(screenVertexArray, 0, screenVertexBuffer, 0, sizeof(float) * 4);
		glVertexArrayElementBuffer(screenVertexArray, screenIndexBuffer);
	}
	
	// skybox
	{
		const float skyboxVertices[] = {
			// positions          
			-1.0f,  1.0f, -1.0f,
			-1.0f, -1.0f, -1.0f,
			 1.0f, -1.0f, -1.0f,
			 1.0f, -1.0f, -1.0f,
			 1.0f,  1.0f, -1.0f,
			-1.0f,  1.0f, -1.0f,

			-1.0f, -1.0f,  1.0f,
			-1.0f, -1.0f, -1.0f,
			-1.0f,  1.0f, -1.0f,
			-1.0f,  1.0f, -1.0f,
			-1.0f,  1.0f,  1.0f,
			-1.0f, -1.0f,  1.0f,

			 1.0f, -1.0f, -1.0f,
			 1.0f, -1.0f,  1.0f,
			 1.0f,  1.0f,  1.0f,
			 1.0f,  1.0f,  1.0f,
			 1.0f,  1.0f, -1.0f,
			 1.0f, -1.0f, -1.0f,

			-1.0f, -1.0f,  1.0f,
			-1.0f,  1.0f,  1.0f,
			 1.0f,  1.0f,  1.0f,
			 1.0f,  1.0f,  1.0f,
			 1.0f, -1.0f,  1.0f,
			-1.0f, -1.0f,  1.0f,

			-1.0f,  1.0f, -1.0f,
			 1.0f,  1.0f, -1.0f,
			 1.0f,  1.0f,  1.0f,
			 1.0f,  1.0f,  1.0f,
			-1.0f,  1.0f,  1.0f,
			-1.0f,  1.0f, -1.0f,

			-1.0f, -1.0f, -1.0f,
			-1.0f, -1.0f,  1.0f,
			 1.0f, -1.0f, -1.0f,
			 1.0f, -1.0f, -1.0f,
			-1.0f, -1.0f,  1.0f,
			 1.0f, -1.0f,  1.0f
		};

		glCreateVertexArrays(1, &skyboxVertexArray);

		glEnableVertexArrayAttrib(skyboxVertexArray, 0);
		glVertexArrayAttribFormat(skyboxVertexArray, 0, 3, GL_FLOAT, GL_FALSE, 0);
		glVertexArrayAttribBinding(skyboxVertexArray, 0, 0);

		glCreateBuffers(1, &cubeVertexBuffer);
		glNamedBufferStorage(cubeVertexBuffer, sizeof(skyboxVertices), skyboxVertices, 0);

		glVertexArrayVertexBuffer(skyboxVertexArray, 0, cubeVertexBuffer, 0, 3 * sizeof(float));
	}
}

void Renderer::cleanup()
{
	glDeleteVertexArrays(1, &modelVertexArray);
	
	glDeleteVertexArrays(1, &screenVertexArray);
	glDeleteBuffers(1, &screenVertexBuffer);
	glDeleteBuffers(1, &screenIndexBuffer);
}

void Renderer::renderModel(Shader& shader, const Model& model, const glm::mat4& matrix)
{
	glBindVertexArray(modelVertexArray);
	for (auto& topNode : model.topNodes)
	{
		drawModel(shader, model, matrix, topNode);
	}
}

void Renderer::renderScreen(Shader& shader, GLuint textureBuffer)
{
	glBindVertexArray(screenVertexArray);
	glBindTextureUnit(0, textureBuffer);
	shader.setInt("screenTexture", 0);
	glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
}

void Renderer::renderSkybox(Shader& shader, GLuint cubemapTexture)
{
	glBindVertexArray(skyboxVertexArray);
	glBindTextureUnit(0, cubemapTexture);
	shader.setInt("skybox", 0);
	glDrawArrays(GL_TRIANGLES, 0, 36);
}

void Renderer::drawModel(Shader& shader, const Model& model, const glm::mat4& matrix, const std::shared_ptr<Node>& node)
{
	// lambda-function for activating textures and setting texture parameters
	auto activateTexture = [&](const Texture& texture, int textureUnit)
	{
		const auto& sampler = model.samplers[texture.samplerIndex];

		glBindTextureUnit(textureUnit, texture.texture);

		glTextureParameteri(texture.texture, GL_TEXTURE_MAG_FILTER, sampler.magFilter);
		glTextureParameteri(texture.texture, GL_TEXTURE_MIN_FILTER, sampler.minFilter);
		glTextureParameteri(texture.texture, GL_TEXTURE_WRAP_S, sampler.wrapS);
		glTextureParameteri(texture.texture, GL_TEXTURE_WRAP_T, sampler.wrapT);
	};

	// draw if node is mesh node
	auto meshNode = std::static_pointer_cast<MeshNode>(node);
	if (meshNode)
	{
		const glm::mat4 modelMatrix = matrix * meshNode->localTransform;
		const glm::mat4 normalMatrix = glm::transpose(glm::inverse(modelMatrix));

		shader.setMat4("model", modelMatrix);
		shader.setMat4("normalMat", normalMatrix);

		for (const auto& primitive : model.meshes[meshNode->meshIndex].primitives)
		{
			const auto& material = model.materials[primitive.materialIndex];

			// update base color, metallic, and roughness factors
			shader.setVec3("material.baseColorFactor", material.baseColorFactor);
			shader.setFloat("material.metallicFactor", material.metallicFactor);
			shader.setFloat("material.roughnessFactor", material.roughnessFactor);

			// activate textures
			activateTexture(model.srgbTextures.at(material.baseColorTexture), 0);
			activateTexture(model.linearTextures.at(material.metallicRoughnessTexture), 1);

			shader.setInt("material.baseColorTexture", 0);
			shader.setInt("material.metallicRoughnessTexture", 1);

			// handling normals
			shader.setBool("material.useNormalTexture", material.hasNormalMap);
			if (material.hasNormalMap)
			{
				activateTexture(model.linearTextures.at(material.normalTexture), 2);
				shader.setInt("material.normalTexture", 2);
			}

			// draw primitive
			glVertexArrayVertexBuffer(modelVertexArray, 0, primitive.vertexBuffer, 0, sizeof(Vertex));
			glVertexArrayElementBuffer(modelVertexArray, primitive.indexBuffer);
			glDrawElements(GL_TRIANGLES, primitive.indexCount, GL_UNSIGNED_INT, 0);
		}

		// draw children nodes
		for (auto& child : node->children)
		{
			drawModel(shader, model, modelMatrix, child);
		}
	}
	else
	{
		// draw children nodes
		for (auto& child : node->children)
		{
			drawModel(shader, model, matrix, child);
		}
	}
}
