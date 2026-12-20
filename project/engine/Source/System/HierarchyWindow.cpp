#include "HierarchyWindow.h"
#include "EntityComponentSystem.h"
#include "SelectionContext.h"
#include "Transform.h"
#include "EntityName.h"
#include <string>

#ifdef USE_IMGUI
#include <imgui.h>
#endif // USE_IMGUI

void HierarchyWindow::Draw() {
#ifdef USE_IMGUI
	if (!isOpen_) {
		return;
	}

	// ウィンドウの描画
	if (ImGui::Begin("Hierarchy", &isOpen_)) {
		for (Entity entity : registry_->GetAllAliveEntities()) {
			auto relationship = registry_->GetComponent<Relationship>(entity);
			if (!relationship || relationship->parent == std::numeric_limits<Entity>::max()) {
				DrawEntity(entity);
			}
		}

		if (destroyEntity_ != std::numeric_limits<Entity>::max()) {
			registry_->DestroyEntity(destroyEntity_);
			destroyEntity_ = std::numeric_limits<Entity>::max();
		}

		if (ImGui::Button("Create Entity")) {
			Entity entity = registry_->GenerateEntity();
			registry_->AddComponent(entity, EntityName{ .value = "Entity" + std::to_string(entity) });
		}
	}
	ImGui::End();
#endif // USE_IMGUI
}

void HierarchyWindow::Edit() {
#ifdef USE_IMGUI
	ImGui::Checkbox("Hierarchy", &isOpen_);
#endif // USE_IMGUI
}

void HierarchyWindow::DrawEntity([[maybe_unused]] Entity entity) {
#ifdef USE_IMGUI
	// ImGuiのツリーノードのフラグを設定
	ImGuiTreeNodeFlags flags = 0;
	auto relationship = registry_->GetComponent<Relationship>(entity);
	if (!relationship || relationship->children.empty()) {
		flags |= ImGuiTreeNodeFlags_Leaf;
	}

	// ツリーノードの描画
	bool open = false;
	auto name = registry_->GetComponent<EntityName>(entity);
	if (name && !name->value.empty()) {
		open = ImGui::TreeNodeEx(name->value.c_str(), flags);
	} else {
		open = ImGui::TreeNodeEx(("Entity " + std::to_string(entity)).c_str(), flags);
	}

	if (ImGui::BeginPopupContextItem()) {
		if (ImGui::MenuItem("Delete Entity")) {
			destroyEntity_ = entity;
		}
		ImGui::EndPopup();
	}

	// エンティティがクリックされた場合、選択コンテキストを更新
	if (ImGui::IsWindowFocused() && ImGui::IsItemClicked()) {
		selection_->selectedEntity = entity;
		flags |= ImGuiTreeNodeFlags_Selected;
	}

	// 子エンティティの描画
	if (open) {
		if (relationship) {
			for (Entity child : relationship->children) {
				DrawEntity(child);
			}
		}
		ImGui::TreePop();
	}
#endif // USE_IMGUI
}