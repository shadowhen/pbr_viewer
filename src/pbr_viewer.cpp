#include "pbr_viewer.h"

#include <fstream>
#include <iostream>

bool try_read_file(const std::filesystem::path& path, std::string& output)
{
	// open file
	std::ifstream file(path);

	// check if the file is open
	if (!file.is_open())
	{
		file.close();
		return false;
	}

	// extract data from file into stringstream
	std::stringstream stream;
	file >> stream.rdbuf();
	file.close();

	// copy stringstream's data to output
	output = stream.str();

	return true;
}

bool try_compile_shader(const std::string& source, GLenum shaderType, unsigned int& shader)
{
	unsigned int tempShader = glCreateShader(shaderType);
	const char* shaderCode = source.c_str();
	glShaderSource(tempShader, 1, &shaderCode, nullptr);
	glCompileShader(tempShader);

	int success;
	glGetShaderiv(tempShader, GL_COMPILE_STATUS, &success);
	if (!success)
	{
		// output info log
		char infoLog[512];
		glGetShaderInfoLog(tempShader, 512, nullptr, infoLog);

		std::string shaderStr = shaderType == GL_VERTEX_SHADER ? "VERTEX" : "FRAGMENT";
		std::cerr << shaderStr + "_SHADER:COMPILE_FAILED\n" << infoLog << "\n";

		// cleanup
		glDeleteShader(tempShader);

		return false;
	}

	shader = tempShader;
	return true;
}

bool try_compile_program(const std::filesystem::path& vertexShaderPath, const std::filesystem::path& fragmentShaderPath, unsigned int& program)
{
	std::string vertexSourceCode;
	std::string fragmentSourceCode;

	// Read shader code from shader paths
	if (!try_read_file(vertexShaderPath, vertexSourceCode))
	{
		std::cerr << "Failed to read vertex shader: " << vertexShaderPath << "\n";
		return false;
	}
	if (!try_read_file(fragmentShaderPath, fragmentSourceCode))
	{
		std::cerr << "Failed to read fragment shader: " << vertexShaderPath << "\n";
		return false;
	}

	// compile shaders
	unsigned int vertexShader, fragmentShader;
	if (!try_compile_shader(vertexSourceCode, GL_VERTEX_SHADER, vertexShader) ||
		!try_compile_shader(fragmentSourceCode, GL_FRAGMENT_SHADER, fragmentShader))
	{
		return false;
	}

	unsigned int tempProgram = glCreateProgram();

	// attach shaders and link program
	glAttachShader(tempProgram, vertexShader);
	glAttachShader(tempProgram, fragmentShader);
	glLinkProgram(tempProgram);

	// delete shaders since they are going to be unused
	glDeleteShader(vertexShader);
	glDeleteShader(fragmentShader);

	int success;
	glGetProgramiv(program, GL_LINK_STATUS, &success);
	if (!success)
	{
		char infoLog[512];
		glGetProgramInfoLog(program, 512, nullptr, infoLog);
		std::cerr << "PROGRAM:LINK_FAILED:\n" << infoLog << "\n";
		return false;
	}

	program = tempProgram;
	return true;
}

bool try_load_texture(const std::filesystem::path& path, bool isSRGB, unsigned int& texture)
{
	if (path.empty())
		return false;

	// load image
	int width, height, nrChannels;
	unsigned char* data = stbi_load(path.string().c_str(), &width, &height, &nrChannels, 0);
	if (data == nullptr)
		return false;

	unsigned int tempTexture;
	glGenTextures(1, &tempTexture);

	glBindTexture(GL_TEXTURE_2D, tempTexture);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

	GLenum format;
	GLenum internalFormat;
	switch (nrChannels)
	{
		case 1:
			internalFormat = GL_RED;
			format = internalFormat;
			break;
		case 3:
			internalFormat = isSRGB ? GL_SRGB : GL_RGB;
			format = GL_RGB;
			break;
		case 4:
			internalFormat = isSRGB ? GL_SRGB_ALPHA : GL_RGBA;
			format = GL_RGBA;
			break;
	}

	glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, width, height, 0, format, GL_UNSIGNED_BYTE, data);
	glGenerateMipmap(GL_TEXTURE_2D);

	glBindTexture(GL_TEXTURE_2D, 0);

	stbi_image_free(data);

	texture = tempTexture;
	return true;
}

unsigned int load_texture_from_file(const std::filesystem::path& path, bool isSRGB)
{
	unsigned int textureId;
	if (!try_load_texture(path, isSRGB, textureId))
	{
		throw std::runtime_error("Failed to load texture:" + path.string());
	}
	return textureId;
}

unsigned int load_cubemap_from_files(const std::vector<std::filesystem::path> faces)
{
	unsigned int textureCubemap;

	glCreateTextures(GL_TEXTURE_CUBE_MAP, 1, &textureCubemap);

	bool allocatedStorage = false;

	int width, height, nrChannels;
	unsigned char* data;

	for (int i = 0; i < faces.size(); i++)
	{
		data = stbi_load(faces[i].string().c_str(), &width, &height, &nrChannels, 0);
		if (data)
		{
			if (!allocatedStorage)
			{
				glTextureStorage2D(textureCubemap, 1, GL_RGB8, width, height);
				allocatedStorage = true;
			}

			glTextureSubImage3D(textureCubemap, 0, 0, 0, i, width, height, 1, GL_RGB, GL_UNSIGNED_BYTE, data);
			stbi_image_free(data);
		}
		else
		{
			std::cerr << "Cubemap tex failed to load at path: " << faces[i] << "\n";
			stbi_image_free(data);
		}
	}

	glTextureParameteri(textureCubemap, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTextureParameteri(textureCubemap, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTextureParameteri(textureCubemap, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTextureParameteri(textureCubemap, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTextureParameteri(textureCubemap, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

	return textureCubemap;
}
