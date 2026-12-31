#include "model.h"

#include "pbr_viewer.h"

#include <glm/ext.hpp>
#include <fastgltf/tools.hpp>


bool Model::defaultTexturesInitialized = false;

Material Model::defaultMaterial = {
	.baseColorFactor = glm::vec3(1.0f),
	.metallicFactor = 0.0f,
	.roughnessFactor = 0.5f,
	.baseColorTexture = 0,
	.metallicRoughnessTexture = 0
};

Texture Model::defaultTexture = {
	.texture = 0,
	.samplerIndex = 0
};

TextureSampler Model::defaultSampler = { 
	.magFilter = GL_LINEAR, 
	.minFilter = GL_LINEAR, 
	.wrapS = GL_REPEAT, 
	.wrapT = GL_REPEAT 
};

Model::Model(const std::filesystem::path& path)
{
	loadAsset(path);
}

Model::~Model()
{
	// delete textures from GPU memory
	for (auto& texture : srgbTextures)
	{
		if (texture.second.texture == defaultTexture.texture)
			continue;
		
		glDeleteTextures(1, &texture.second.texture);
	}
	for (auto& texture : linearTextures)
	{
		if (texture.second.texture == defaultTexture.texture)
			continue;

		glDeleteTextures(1, &texture.second.texture);
	}

	// delete meshes from GPU memory
	for (auto& mesh : meshes)
	{
		for (auto& primitive : mesh.primitives)
		{
			glDeleteBuffers(1, &primitive.vertexBuffer);
			glDeleteBuffers(1, &primitive.indexBuffer);
		}
	}
}

void Model::loadAsset(const std::filesystem::path& path)
{
	auto data = fastgltf::GltfDataBuffer::FromPath(path);
	if (data.error() != fastgltf::Error::None)
	{
		throw std::runtime_error("Failed to load GLTF: " + std::string(fastgltf::getErrorMessage(data.error())));
	}

	constexpr auto options = fastgltf::Options::GenerateMeshIndices;

	fastgltf::Parser parser;
	fastgltf::Asset asset;

	const auto gltfType = fastgltf::determineGltfFileType(data.get());
	auto load = parser.loadGltf(data.get(), path.parent_path(), options);
	if (load.error() == fastgltf::Error::None)
	{
		asset = std::move(load.get());
	}
	else
	{
		throw std::runtime_error("Failed to load GLTF: " + std::string(fastgltf::getErrorMessage(load.error())));
	}

	parentPath = path.parent_path().string();

	initDefaults();
	processNodes(asset);
	processMeshes(asset);
	processMaterials(asset);
	processSamplers(asset);
}

void Model::initDefaults()
{
	// ensure default texture is initialized for default material
	if (!defaultTexturesInitialized)
	{
		initDefaultTextures();
	}

	materials.push_back(defaultMaterial);
	linearTextures.insert({ 0, defaultTexture });
	srgbTextures.insert({ 0, defaultTexture });
	samplers.push_back(defaultSampler);
}

void Model::processNodes(const fastgltf::Asset& asset)
{
	// create nodes from asset's nodes
	for (const auto& node : asset.nodes)
	{
		std::shared_ptr<Node> outNode;
		if (node.meshIndex.has_value())
		{
			auto meshNode = std::make_shared<MeshNode>();
			meshNode->meshIndex = node.meshIndex.value();
			outNode = meshNode;
		}
		else
		{
			outNode = std::make_shared<Node>();
		}

		std::visit(fastgltf::visitor{
			[](auto& arg) {},
			[&](const fastgltf::TRS trs) {
				glm::mat4 model{ 1.0f };
				model = glm::scale(model,{ trs.scale.x(), trs.scale.y(), trs.scale.z() });
				model = glm::mat4_cast(glm::quat{ trs.rotation.w(), trs.rotation.x(), trs.rotation.y(), trs.rotation.z() }) * model;
				model = glm::translate(model,{ trs.translation.x(), trs.translation.y(), trs.translation.z() });
				outNode->localTransform = std::move(model);
			}
		}, node.transform);

		nodes.emplace_back(outNode);
	}

	// setup scene node hierarchy
	for (int i = 0; i < asset.nodes.size(); i++)
	{
		const auto& node = asset.nodes[i];
		auto& sceneNode = nodes[i];
		
		for (const auto& child : node.children)
		{
			auto& childNode = nodes[child];
			childNode->parent = sceneNode;
			sceneNode->children.emplace_back(childNode);
		}
	}

	// setup top nodes
	for (const auto& node : nodes)
	{
		if (node->parent == nullptr)
		{
			topNodes.emplace_back(node);
		}
	}
}

void Model::processMeshes(const fastgltf::Asset& asset)
{
	for (const auto& mesh : asset.meshes)
	{
		std::vector<Primitive> primitives;

		for (const auto& primitive : mesh.primitives)
		{
			// check and fetch position attribute and accessor 
			// if there are positions for the primitive
			const auto position = primitive.findAttribute("POSITION");
			if (position == primitive.attributes.end())
				continue;
			const auto& positionAccessor = asset.accessors[position->accessorIndex];

			// reserve number of vertices to number of positions on the primitive
			std::vector<Vertex> vertices;
			vertices.reserve(positionAccessor.count);

			// copy positions to vertices' positions
			fastgltf::iterateAccessor<fastgltf::math::fvec3>(
				asset,
				positionAccessor,
				[&](fastgltf::math::fvec3 pos) {
					vertices.push_back({ .position = { pos.x(), pos.y(), pos.z() } });
				}
			);

			// copy indices
			std::vector<unsigned int> indices;
			const auto& indicesAccessor = asset.accessors[primitive.indicesAccessor.value()];
			indices.reserve(indicesAccessor.count);
			fastgltf::iterateAccessor<unsigned int>(
				asset,
				indicesAccessor,
				[&](unsigned int index) {
					indices.push_back(index);
				}
			);

			// copy normals
			if (const auto normal = primitive.findAttribute("NORMAL"); normal != primitive.attributes.end())
			{
				const auto& normalAccessor = asset.accessors[normal->accessorIndex];
				fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec3>(
					asset,
					normalAccessor,
					[&](fastgltf::math::fvec3 normal, size_t i) {
						vertices[i].normal = { normal.x(), normal.y(), normal.z() };
					}
				);
			}

			// copy texture coordinates
			if (const auto texCoord = primitive.findAttribute("TEXCOORD_0"); texCoord != primitive.attributes.end())
			{
				const auto& texCoordAccessor = asset.accessors[texCoord->accessorIndex];
				fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec2>(
					asset,
					texCoordAccessor,
					[&](fastgltf::math::fvec2 texCoord, size_t i) {
						vertices[i].texCoords = { texCoord.x(), texCoord.y() };
					}
				);
			}
			
			if (const auto tangent = primitive.findAttribute("TANGENT"); tangent != primitive.attributes.end())
			{
				// copy tangents from the primitive
				const auto& tangentAccessor = asset.accessors[tangent->accessorIndex];
				fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec4>(
					asset,
					tangentAccessor,
					[&](fastgltf::math::fvec4 tangent, size_t i) {
						vertices[i].tangent = { tangent.x(), tangent.y(), tangent.z(), tangent.w() };
					}
				);
			}
			else
			{
				// generate tangents if there are no tangents from primitive
				calculateTangents(vertices, indices);
			}

			// create vertex and index buffers for primitive
			unsigned int VBO, EBO;

			glCreateBuffers(1, &VBO);
			glCreateBuffers(1, &EBO);
			
			glNamedBufferData(VBO, vertices.size() * sizeof(Vertex), &vertices[0], GL_STATIC_DRAW);
			glNamedBufferData(EBO, indices.size() * sizeof(unsigned int), &indices[0], GL_STATIC_DRAW);

			Primitive outPrimitive{};
			outPrimitive.vertexBuffer = VBO;
			outPrimitive.indexBuffer = EBO;
			outPrimitive.indexCount = indices.size();

			if (primitive.materialIndex.has_value())
			{
				outPrimitive.materialIndex = primitive.materialIndex.value() + 1; // offset for default material
			}
			else
			{
				outPrimitive.materialIndex = 0;
			}

			primitives.push_back(outPrimitive);
		}

		meshes.emplace_back(primitives);
	}
}

void Model::processMaterials(const fastgltf::Asset& asset)
{
	for (const auto& material : asset.materials)
	{
		const auto& pbr = material.pbrData;

		Material outMaterial;
		outMaterial.baseColorFactor = { pbr.baseColorFactor[0], pbr.baseColorFactor[1], pbr.baseColorFactor[2] };
		outMaterial.metallicFactor = pbr.metallicFactor;
		outMaterial.roughnessFactor = pbr.roughnessFactor;

		outMaterial.baseColorTexture = pbr.baseColorTexture ? 
			loadTexture(asset, *pbr.baseColorTexture, TextureColorspace::SRGB) : 0;
		outMaterial.metallicRoughnessTexture = pbr.metallicRoughnessTexture ?
			loadTexture(asset, *pbr.metallicRoughnessTexture, TextureColorspace::Linear) : 0;

		if (material.normalTexture.has_value())
		{
			outMaterial.normalTexture = loadTexture(asset, *material.normalTexture, TextureColorspace::Linear);
			outMaterial.hasNormalMap = true;
		}
		else
		{
			outMaterial.normalTexture = {};
			outMaterial.hasNormalMap = false;
		}

		materials.push_back(outMaterial);
	}
}

void Model::processSamplers(const fastgltf::Asset& asset)
{
	for (const auto& sampler : asset.samplers)
	{
		TextureSampler outSampler;

		outSampler.magFilter = sampler.magFilter.has_value() ? static_cast<GLint>(sampler.magFilter.value()) : GL_LINEAR;
		outSampler.minFilter = sampler.minFilter.has_value() ? static_cast<GLint>(sampler.minFilter.value()) : GL_LINEAR;
		outSampler.wrapS = static_cast<GLint>(sampler.wrapS);
		outSampler.wrapT = static_cast<GLint>(sampler.wrapT);

		samplers.push_back(outSampler);
	}
}

unsigned int Model::loadTexture(const fastgltf::Asset& asset, const fastgltf::TextureInfo& textureInfo, TextureColorspace colorspace)
{
	auto& textures = colorspace == TextureColorspace::Linear ? linearTextures : srgbTextures;
	auto textureIndex = textureInfo.textureIndex + 1;

	// check if there is loaded texture already
	if (auto found = textures.find(textureIndex); found != textures.end())
		return found->first;

	// try to access image from glTF asset
	const auto& texture = asset.textures[textureInfo.textureIndex];
	if (!texture.imageIndex.has_value())
		return 0;
	const auto& image = asset.images[texture.imageIndex.value()];

	int width = 0, height = 0, nrChannels = 0;
	unsigned char* data = nullptr;

	std::visit(fastgltf::visitor{
		[](auto& arg) {},
		[&](const fastgltf::sources::URI& filePath) {
			// make path to the image
			std::string fpath{ filePath.uri.path().begin(), filePath.uri.path().end() };
			fpath = parentPath + '/' + fpath;

			data = stbi_load(fpath.c_str(), &width, &height, &nrChannels, 0);
		},
		[&](const fastgltf::sources::Array& vector) {
			data = stbi_load_from_memory(reinterpret_cast<const stbi_uc*>(vector.bytes.data()),
				static_cast<int>(vector.bytes.size()), &width, &height, &nrChannels, 0);
		},
		[&](const fastgltf::sources::BufferView& view) {
			auto& bufferView = asset.bufferViews[view.bufferViewIndex];
			auto& buffer = asset.buffers[bufferView.bufferIndex];

			std::visit(fastgltf::visitor{
				[](auto& arg) {},
				[&](const fastgltf::sources::Array& vector) {
					data = stbi_load_from_memory(reinterpret_cast<const stbi_uc*>(vector.bytes.data() + bufferView.byteOffset),
						static_cast<int>(bufferView.byteLength), &width, &height, &nrChannels, 0);
				}
			}, buffer.data);
		},
	}, image.data);

	if (data == nullptr)
	{
		throw std::runtime_error("Failed to load data from image");
	}

	GLenum format = nrChannels == 4 ? GL_RGBA : GL_RGB;
	GLenum internalFormat;
	if (colorspace == TextureColorspace::Linear)
	{
		internalFormat = nrChannels == 4 ? GL_RGBA8 : GL_RGBA8;
	}
	else	
	{
		internalFormat = nrChannels == 4 ? GL_SRGB8: GL_SRGB8_ALPHA8;
	}

	GLuint glTex;
	glGenTextures(1, &glTex);
	glCreateTextures(GL_TEXTURE_2D, 1, &glTex);
	glTextureStorage2D(glTex, 1, internalFormat, width, height);
	glTextureSubImage2D(glTex, 0, 0, 0, width, height, format, GL_UNSIGNED_BYTE, data);
	glGenerateTextureMipmap(glTex);

	stbi_image_free(data);

	Texture outTexture{};
	outTexture.texture = glTex;
	outTexture.samplerIndex = texture.samplerIndex.has_value() ? texture.samplerIndex.value() + 1 : 0;

	// add newly loaded texture to loaded textures
	textures.insert({ textureIndex , outTexture });

	return textureIndex;
}

void Model::calculateTangents(std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices)
{
	std::vector<glm::vec3> tangents{ vertices.size(), glm::vec3(0.0f) };
	std::vector<glm::vec3> bitangents{ vertices.size(), glm::vec3(0.0f) };

	// calculate and add tangents for vertices by looping through triangles with three indicies
	for (size_t i = 0; i + 2 < indices.size(); i += 3)
	{
		size_t i0 = indices[i];
		size_t i1 = indices[i + 1];
		size_t i2 = indices[i + 2];

		Vertex& v1 = vertices[i0];
		Vertex& v2 = vertices[i1];
		Vertex& v3 = vertices[i2];
	
		glm::vec3 edge1 = v2.position - v1.position;
		glm::vec3 edge2 = v3.position - v1.position;
		glm::vec2 deltaUV1 = v2.texCoords - v1.texCoords;
		glm::vec2 deltaUV2 = v3.texCoords - v1.texCoords;

		float determinant = deltaUV1.x * deltaUV2.y - deltaUV2.y * deltaUV1.x;
		if (std::abs(determinant) < 1e-8f)
			continue;

		float f = 1.0f / determinant;
		glm::vec3 tangent = f * (edge1 * deltaUV2.y - edge2 * deltaUV1.y);
		glm::vec3 bitangent = f * (edge2 * deltaUV1.x - edge1 * deltaUV2.x);

		tangents[i0] += tangent;
		tangents[i1] += tangent;
		tangents[i2] += tangent;

		bitangents[i0] += bitangent;
		bitangents[i1] += bitangent;
		bitangents[i2] += bitangent;
	}

	// orthogonalize and calculate handness
	for (size_t i = 0; i < vertices.size(); i++)
	{
		glm::vec3 N = glm::normalize(vertices[i].normal);
		glm::vec3 T = tangents[i];

		// Gram-Schmidt orthogonalization
		T = glm::normalize(T - glm::dot(T, N) * N);

		float handness = glm::dot(glm::cross(N, T), bitangents[i]) < 0.0f ? -1.0f : 1.0f;

		vertices[i].tangent = glm::vec4(T, handness);
	}
}

void Model::initDefaultTextures()
{
	if (defaultTexturesInitialized)
		return;

	unsigned int texture;
	glGenTextures(1, &texture);

	// create white base color texture
	unsigned char white[] = { 0xff, 0xff, 0xff };
	glBindTexture(GL_TEXTURE_2D, texture);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 1, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, white);
	glGenerateMipmap(GL_TEXTURE_2D);

	glBindTexture(GL_TEXTURE_2D, 0);

	defaultTexturesInitialized = true;
	defaultTexture.texture = texture;
}
