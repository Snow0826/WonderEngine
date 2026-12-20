#pragma once
#include <Entity.h>
#include <limits>

class Registry;
struct SelectionContext;

/// @brief 階層ウィンドウ
class HierarchyWindow final {
public:
	/// @brief コンストラクタ
	/// @param registry レジストリ
	/// @param selection 選択コンテキスト
	HierarchyWindow(Registry *registry, SelectionContext *selection) : registry_(registry), selection_(selection) {}

	/// @brief 描画
	void Draw();

	/// @brief 編集
	void Edit();

private:
	Registry *registry_ = nullptr;	// レジストリ
	SelectionContext *selection_ = nullptr;	// 選択コンテキスト
	Entity destroyEntity_ = std::numeric_limits<Entity>::max();	// 破棄するエンティティ
	bool isOpen_ = false;	// ウィンドウの開閉状態

	/// @brief エンティティの描画
	/// @param entity エンティティ
	void DrawEntity(Entity entity);
};