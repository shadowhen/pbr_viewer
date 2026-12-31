#include "shader.h"

#include <exception>
#include <utility>
#include <glm/ext.hpp>

#include "pbr_viewer.h"

Shader::Shader(const std::filesystem::path& vertexShaderPath, const std::filesystem::path& fragmentShaderPath)
{
	if (!try_compile_program(vertexShaderPath, fragmentShaderPath, ID))
	{
		throw std::runtime_error("Failed to compile shaders: " + vertexShaderPath.string() + " | " + fragmentShaderPath.string());
	}
}

Shader::~Shader()
{
	glDeleteProgram(ID);
}

Shader::Shader(Shader&& other) noexcept
{
	ID = std::exchange(other.ID, 0);
}

Shader& Shader::operator=(Shader&& other) noexcept
{
	ID = std::exchange(other.ID, 0);
	return *this;
}

void Shader::use()
{
	glUseProgram(ID);
}

void Shader::setInt(const std::string& location, int value)
{
	glUniform1i(glGetUniformLocation(ID, location.c_str()), value);
}

void Shader::setFloat(const std::string& location, float value)
{
	glUniform1f(glGetUniformLocation(ID, location.c_str()), value);
}

void Shader::setBool(const std::string& location, bool value)
{
	glUniform1i(glGetUniformLocation(ID, location.c_str()), value);
}

void Shader::setVec3(const std::string& location, const glm::vec3& value)
{
	glUniform3fv(glGetUniformLocation(ID, location.c_str()), 1, glm::value_ptr(value));
}

void Shader::setVec3(const std::string& location, float x, float y, float z)
{
	glUniform3f(glGetUniformLocation(ID, location.c_str()), x, y, z);
}

void Shader::setVec4(const std::string& location, const glm::vec4& value)
{
	glUniform4fv(glGetUniformLocation(ID, location.c_str()), 1, glm::value_ptr(value));
}

void Shader::setVec4(const std::string& location, float x, float y, float z, float w)
{
	glUniform4f(glGetUniformLocation(ID, location.c_str()), x, y, z, w);
}

void Shader::setMat4(const std::string& location, const glm::mat4& value)
{
	glUniformMatrix4fv(glGetUniformLocation(ID, location.c_str()), 1, GL_FALSE, glm::value_ptr(value));
}

void Shader::setUniformBlockBinding(const std::string& uniformBlockName, unsigned int uniformBlockBinding)
{
	unsigned int uniformBlockIndex = glGetUniformBlockIndex(ID, uniformBlockName.c_str());
	glUniformBlockBinding(ID, uniformBlockIndex, uniformBlockBinding);
}
