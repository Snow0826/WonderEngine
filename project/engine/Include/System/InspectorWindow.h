#pragma once
#include <Entity.h>

class Registry;
class ComponentInspectorRegistry;
struct SelectionContext;

/// @brief インスペクタウィンドウ
class InspectorWindow final {
public:
	/// @brief コンストラクタ
	/// @param registry レジストリ
	/// @param componentInspectorRegistry コンポーネントインスペクターレジストリ
	/// @param selection 選択コンテキスト
	InspectorWindow(Registry *registry, ComponentInspectorRegistry *componentInspectorRegistry, SelectionContext *selection)
		: registry_(registry), componentInspectorRegistry_(componentInspectorRegistry), selection_(selection) {
	}

	/// @brief 描画
	void Draw();

	/// @brief 編集
	void Edit();

private:
	Registry *registry_ = nullptr;	// レジストリ
	ComponentInspectorRegistry *componentInspectorRegistry_ = nullptr;	// コンポーネントインスペクターレジストリ
	SelectionContext *selection_ = nullptr;	// 選択コンテキスト
	bool isOpen_ = true;	// ウィンドウの開閉状態

	/// @brief コンポーネントの描画
	/// @param entity エンティティ
	void DrawComponents(Entity entity);

	/// @brief タグコンポーネントの描画
	/// @param entity エンティティ
	void DrawTagComponents(Entity entity);

	/// @brief コンポーネントの追加
	/// @param entity エンティティ
	void AddComponents(Entity entity);
};