#pragma once
#include <Entity.h>
#include <limits>

/// @brief 選択コンテキスト
struct SelectionContext final {
	Entity selectedEntity = std::numeric_limits<Entity>::max();	// 選択されたエンティティ
};