#pragma once
#include <string>
#include <Entity.h>

/// @brief エンティティ名
struct EntityName final {
	std::string value;	// 値
};

class Registry;

/// @brief エンティティ名インスペクター
class EntityNameInspector final {
public:
	/// @brief コンストラクタ
	/// @param registry レジストリ
	EntityNameInspector(Registry *registry) : registry_(registry) {}

	/// @brief エンティティ名インスペクターの描画
	/// @param entity エンティティ
	void Draw(Entity entity);

private:
	Registry *registry_ = nullptr;	// レジストリ
};