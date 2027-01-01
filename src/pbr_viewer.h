#pragma once

#include <filesystem>
#include <vector>

#include "stb_image.h"

#include "model_system.h"

#include "camera.h"
#include "entity.h"
#include "shader.h"
#include "framebuffer.h"
#include "renderer.h"

bool try_read_file(const std::filesystem::path& path, std::string& output);

bool try_compile_shader(const std::string& source, GLenum shaderType, unsigned int& shader);

bool try_compile_program(const std::filesystem::path& vertexShaderPath, const std::filesystem::path& fragmentShaderPath, unsigned int& program);

bool try_load_texture(const std::filesystem::path& path, bool isSRGB, unsigned int& texture);

unsigned int load_texture_from_file(const std::filesystem::path& path, bool isSRGB);

unsigned int load_cubemap_from_files(const std::vector<std::filesystem::path> faces);