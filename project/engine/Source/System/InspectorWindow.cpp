#include "InspectorWindow.h"
#include "EntityComponentSystem.h"
#include "ComponentInspectorRegistry.h"
#include "SelectionContext.h"
#include "EntityName.h"

#ifdef USE_IMGUI
#include <imgui.h>
#endif // USE_IMGUI

void InspectorWindow::Draw() {
#ifdef USE_IMGUI
	if (selection_->selectedEntity == std::numeric_limits<Entity>::max() || !isOpen_) {
		return;
	}

	// ウィンドウの描画
	if (ImGui::Begin("Inspector", &isOpen_)) {
		auto name = registry_->GetComponent<EntityName>(selection_->selectedEntity);
		if (name && !name->value.empty()) {
			ImGui::Text("%s", name->value.c_str());
		} else {
			ImGui::Text("Entity %u", selection_->selectedEntity);
		}

		// コンポーネントの描画
		DrawComponents(selection_->selectedEntity);

		// タグコンポーネントの描画
		DrawTagComponents(selection_->selectedEntity);

		// コンポーネントの追加
		AddComponents(selection_->selectedEntity);
	}
	ImGui::End();
#endif // USE_IMGUI
}

void InspectorWindow::Edit() {
#ifdef USE_IMGUI
	ImGui::Checkbox("Inspector", &isOpen_);
#endif // USE_IMGUI
}

void InspectorWindow::DrawComponents([[maybe_unused]] Entity entity) {
#ifdef USE_IMGUI
	const auto &componentInspectors = componentInspectorRegistry_->GetComponentInspectors();
	for (size_t i = 0; i < componentInspectors.size(); ++i) {
		// コンポーネント描画関数が登録されていない場合はスキップ
		if (!componentInspectors[i].drawFunc) {
			continue;
		}

		// エンティティがコンポーネントを持っていない場合はスキップ
		if (!registry_->HasComponentById(i, entity)) {
			continue;
		}

		// コンポーネントの描画
		componentInspectors[i].drawFunc(entity);

		// コンポーネントの削除
		if (ImGui::BeginPopupContextItem(componentInspectors[i].name.c_str())) {
			if (ImGui::MenuItem("Remove Component")) {
				registry_->RemoveComponentById(i, entity);
			}
			ImGui::EndPopup();
		}
	}
#endif // USE_IMGUI
}

void InspectorWindow::DrawTagComponents([[maybe_unused]] Entity entity) {
#ifdef USE_IMGUI
	if (ImGui::Button("TagComponent")) {
		ImGui::OpenPopup("TagComponentPopup");
	}

	if (ImGui::BeginPopup("TagComponentPopup")) {
		const auto &tagComponents = componentInspectorRegistry_->GetTagComponents();
		for (size_t i = 0; i < tagComponents.size(); i++) {
			// タグコンポーネントが登録されていない場合はスキップ
			if (tagComponents[i].empty()) {
				continue;
			}

			// チェックボックスがtrueならタグコンポーネントを追加、falseならタグコンポーネントを削除
			bool enabled = registry_->HasComponentById(i, entity);
			if (ImGui::MenuItem(tagComponents[i].c_str(), nullptr, &enabled)) {
				if (enabled) {
					registry_->RemoveComponentById(i, entity);
				} else {
					registry_->AddComponentById(i, entity);
				}
			}
		}
		ImGui::EndPopup();
	}
#endif // USE_IMGUI
}

void InspectorWindow::AddComponents([[maybe_unused]] Entity entity) {
#ifdef USE_IMGUI
	if (ImGui::Button("Add Component")) {
		ImGui::OpenPopup("AddComponentPopup");
	}

	if (ImGui::BeginPopup("AddComponentPopup")) {
		const auto &componentInspectors = componentInspectorRegistry_->GetComponentInspectors();
		for (size_t i = 0; i < componentInspectors.size(); ++i) {
			// コンポーネント追加関数が登録されていない場合はスキップ
			if (!componentInspectors[i].addFunc) {
				continue;
			}

			// すでにコンポーネントを持っている場合はスキップ
			if (registry_->HasComponentById(i, entity)) {
				continue;
			}

			// コンポーネントの追加
			if (ImGui::MenuItem(componentInspectors[i].name.c_str())) {
				componentInspectors[i].addFunc(entity);
			}
		}
		ImGui::EndPopup();
	}
#endif // USE_IMGUI
}