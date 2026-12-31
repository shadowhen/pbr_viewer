#pragma once

#include <filesystem>
#include <map>
#include <memory>
#include <queue>
#include <vector>

#include "model.h"

class ModelSystem
{
public:
	ModelSystem();

	unsigned int loadModel(const std::filesystem::path& path);
	void unloadModel(unsigned int id);

	void clearAll();

	std::shared_ptr<Model> getModel(unsigned int id) const;

private:
	std::vector<std::shared_ptr<Model>> models;
	std::queue<size_t> unusedModels;
	
	std::map<unsigned int, size_t> ids;
	unsigned int idCount;
};