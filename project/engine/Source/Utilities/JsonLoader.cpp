#include "JsonLoader.h"
#include <fstream>

nlohmann::json JsonLoader::LoadJsonFile(const std::filesystem::path &path) {
	std::ifstream file(path);

	if (!file.is_open()) {
		throw std::runtime_error("Failed to open JSON: " + path.string());
	}

	return nlohmann::json::parse(file);
}