#pragma once
#include "EntityComponentSystem.h"
#include <functional>
#include <string>

/// @brief コンポーネントインスペクターレジストリ
class ComponentInspectorRegistry final {
public:
	using DrawFunc = std::function<void(Entity)>;	// コンポーネント描画関数の型
	using AddFunc = std::function<void(Entity)>;	// コンポーネント追加関数の型

	/// @brief コンポーネントインスペクター
	struct ComponentInspector final {
		std::string name;	// コンポーネント名
		DrawFunc drawFunc;	// コンポーネント描画関数
		AddFunc addFunc;	// コンポーネント追加関数
	};

	/// @brief コンストラクタ
	/// @param registry レジストリ
	ComponentInspectorRegistry(Registry *registry) : registry_(registry) {}

	/// @brief コンポーネントの登録
	/// @tparam T コンポーネントの型
	/// @param componentName コンポーネント名
	/// @param func コンポーネント描画関数
	template<typename T>
	void RegisterComponent(const std::string &componentName, DrawFunc func) {
		size_t typeId = Registry::GetTypeId<T>();
		if (typeId >= componentInspectors_.size()) {
			componentInspectors_.resize(typeId + 1);
		}

		componentInspectors_[typeId] = ComponentInspector{ .name = componentName, .drawFunc = func, .addFunc = [this](Entity entity) { registry_->AddComponent<T>(entity); } };
	}

	/// @brief タグコンポーネントの登録
	/// @tparam T コンポーネントの型
	/// @param tagName タグ名
	template<typename T>
	void RegisterTagComponent(const std::string &tagName) {
		size_t typeId = Registry::GetTypeId<T>();
		if (typeId >= tagComponents_.size()) {
			tagComponents_.resize(typeId + 1);
		}
		registry_->RegisterComponent<T>();
		tagComponents_[typeId] = tagName;
	}

	/// @brief コンポーネントインスペクターの配列への参照を取得
	/// @return コンポーネントインスペクターの配列への参照
	const std::vector<ComponentInspector> &GetComponentInspectors() const { return componentInspectors_; }

	/// @brief タグコンポーネントの配列への参照を取得
	/// @return タグコンポーネントの配列への参照
	const std::vector<std::string> &GetTagComponents() const { return tagComponents_; }

private:
	Registry *registry_ = nullptr;							// レジストリ
	std::vector<ComponentInspector> componentInspectors_;	// コンポーネントインスペクターの配列
	std::vector<std::string> tagComponents_;				// タグコンポーネントの配列
};