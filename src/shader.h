#pragma once

#include <filesystem>
#include <glm/glm.hpp>

class Shader
{
public:
	Shader() = default;
	Shader(const std::filesystem::path& vertexShaderPath, const std::filesystem::path& fragmentShaderPath);
	~Shader();

	Shader(const Shader&) = delete;
	Shader& operator=(const Shader&) = delete;

	Shader(Shader&& other) noexcept;
	Shader& operator=(Shader&& other) noexcept;
	
	void use();

	void setInt(const std::string& location, int value);
	void setFloat(const std::string& location, float value);
	void setBool(const std::string& location, bool value);
	void setVec3(const std::string& location, const glm::vec3& value);
	void setVec3(const std::string& location, float x, float y, float z);
	void setVec4(const std::string& location, const glm::vec4& value);
	void setVec4(const std::string& location, float x, float y, float z, float w);
	void setMat4(const std::string& location, const glm::mat4& value);

	void setUniformBlockBinding(const std::string& uniformBlockName, unsigned int uniformBlockBinding);

private:
	unsigned int ID;
};