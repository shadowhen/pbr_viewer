#pragma once

#include <filesystem>
#include <unordered_map>

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <fastgltf/core.hpp>
#include <fastgltf/types.hpp>

#include "shader.h"

struct Vertex
{
	glm::vec3 position;
	glm::vec3 normal;
	glm::vec2 texCoords;
	glm::vec4 tangent;
};

struct Node 
{
	glm::mat4 localTransform;
	std::shared_ptr<Node> parent;
	std::vector<std::shared_ptr<Node>> children;
};

struct MeshNode : Node
{
	size_t meshIndex;
};

enum class TextureColorspace
{
	Linear,
	SRGB
};

struct Texture
{
	GLuint texture;
	size_t samplerIndex;
};

struct TextureSampler
{
	GLint magFilter;
	GLint minFilter;
	GLint wrapS;
	GLint wrapT;
};

struct Material
{
	glm::vec3 baseColorFactor;
	float metallicFactor;
	float roughnessFactor;

	size_t baseColorTexture;
	size_t metallicRoughnessTexture;
	size_t normalTexture;

	bool hasNormalMap;
};

struct Primitive
{
	GLuint vertexBuffer;
	GLuint indexBuffer;

	size_t indexCount;
	size_t materialIndex;
};

struct Mesh
{
	std::vector<Primitive> primitives;
};

class Model
{
public:
	Model(const std::filesystem::path& path);
	~Model();

	Model(const Model&) = delete;
	Model& operator=(const Model&) = delete;

	Model(Model&&) noexcept = default;
	Model& operator=(Model&&) noexcept = default;

	std::vector<std::shared_ptr<Node>> nodes;
	std::vector<Mesh> meshes;
	std::vector<Material> materials;

	std::unordered_map<size_t, Texture> linearTextures;
	std::unordered_map<size_t, Texture> srgbTextures;

	std::vector<TextureSampler> samplers;

	std::vector<std::shared_ptr<Node>> topNodes;

private:
	std::string parentPath;

	void loadAsset(const std::filesystem::path& path);
	
	void initDefaults();

	void processNodes(const fastgltf::Asset& asset);
	void processMeshes(const fastgltf::Asset& asset);
	void processMaterials(const fastgltf::Asset& asset);
	void processSamplers(const fastgltf::Asset& asset);

	unsigned int loadTexture(const fastgltf::Asset& asset, const fastgltf::TextureInfo& textureInfo, TextureColorspace colorspace);

	static void calculateTangents(std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices);

	// default image
	static void initDefaultTextures();
	static bool defaultTexturesInitialized;
	static Texture defaultTexture;
	static Material defaultMaterial;
	static TextureSampler defaultSampler;
};