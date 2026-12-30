#pragma once
#include <nlohmann/json.hpp>

namespace JsonLoader {
	/// @brief JSONファイルを読み込む
	/// @param path ファイルパス
	/// @return 読み込んだJSON
	nlohmann::json LoadJsonFile(const std::filesystem::path &path);
};