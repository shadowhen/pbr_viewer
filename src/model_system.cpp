#include "model_system.h"

ModelSystem::ModelSystem() :
	models{}, unusedModels{}, ids{}, idCount{0}
{
}

unsigned int ModelSystem::loadModel(const std::filesystem::path& path)
{
	auto model = std::make_shared<Model>(path);
	unsigned int modelIndex;

	// check if there are any unused ids
	if (!unusedModels.empty())
	{
		size_t index = unusedModels.front();
		unusedModels.pop();
		models[index] = model;

		modelIndex = index;
	}
	else
	{
		models.push_back(model);
		modelIndex = models.size() - 1;
	}

	// load and push back model
	unsigned int id = idCount++;
	ids.insert({ id, modelIndex });

	return id;
}

void ModelSystem::unloadModel(unsigned int id)
{
	auto found = ids.find(id);
	if (found == ids.end())
		return;

	size_t index = found->second;
	models[index] = nullptr;
	unusedModels.push(index);
	ids.erase(id);
}

void ModelSystem::clearAll()
{
	for (auto it = ids.begin(); it != ids.end(); ++it)
	{
		size_t index = it->second;
		models[index] = nullptr;
		unusedModels.push(index);
	}
	ids.clear();
}

std::shared_ptr<Model> ModelSystem::getModel(unsigned int id) const
{
	auto found = ids.find(id);
	if (found == ids.end())
		return nullptr;
	return models[found->second];
}
