#include "LeafInfo.h"
#include "EntityComponentSystem.h"
#include "GPUDataIndexPool.h"

#ifdef USE_IMGUI
#include <imgui.h>
#endif // USE_IMGUI

void LeafInfoSystem::TransferLeafInfo(GPUDataIndexPool<LeafInfo> &pool) {
	registry_->ForEach<LeafInfo, Index<LeafInfo>, DirtyLeafInfo>([&](Entity entity, LeafInfo *leafInfo, Index<LeafInfo> *index, DirtyLeafInfo *dirtyLeafInfo) {
		pool.Update(*index, *leafInfo);
		}, exclude<Disabled>());
}

void LeafInfoInspector::Draw([[maybe_unused]] Entity entity) {
#ifdef USE_IMGUI
	if (ImGui::TreeNode("LeafInfo")) {
		if (auto leafInfo = registry_->GetComponent<LeafInfo>(entity)) {
			if (ImGui::DragFloat("uvScaleX", &leafInfo->uvScaleX)) {
				registry_->AddComponent(entity, DirtyLeafInfo{});
			}

			if (ImGui::DragFloat2("tipA", &leafInfo->tipA.x)) {
				registry_->AddComponent(entity, DirtyLeafInfo{});
			}

			if (ImGui::DragFloat2("tipB", &leafInfo->tipB.x)) {
				registry_->AddComponent(entity, DirtyLeafInfo{});
			}

			if (ImGui::DragFloat2("upperControlA", &leafInfo->upperControlA.x)) {
				registry_->AddComponent(entity, DirtyLeafInfo{});
			}

			if (ImGui::DragFloat2("upperControlB", &leafInfo->upperControlB.x)) {
				registry_->AddComponent(entity, DirtyLeafInfo{});
			}

			if (ImGui::DragFloat2("lowerControlA", &leafInfo->lowerControlA.x)) {
				registry_->AddComponent(entity, DirtyLeafInfo{});
			}

			if (ImGui::DragFloat2("lowerControlB", &leafInfo->lowerControlB.x)) {
				registry_->AddComponent(entity, DirtyLeafInfo{});
			}

			if (ImGui::DragFloat2("veinA", &leafInfo->veinA.x)) {
				registry_->AddComponent(entity, DirtyLeafInfo{});
			}

			if (ImGui::DragFloat2("veinB", &leafInfo->veinB.x)) {
				registry_->AddComponent(entity, DirtyLeafInfo{});
			}

			if (ImGui::DragFloat2("veinControlA", &leafInfo->veinControlA.x)) {
				registry_->AddComponent(entity, DirtyLeafInfo{});
			}

			if (ImGui::DragFloat2("veinControlB", &leafInfo->veinControlB.x)) {
				registry_->AddComponent(entity, DirtyLeafInfo{});
			}

			if (ImGui::DragFloat("minVeinWidth", &leafInfo->minVeinWidth)) {
				registry_->AddComponent(entity, DirtyLeafInfo{});
			}

			if (ImGui::DragFloat2("maxVeinWidth", &leafInfo->maxVeinWidth)) {
				registry_->AddComponent(entity, DirtyLeafInfo{});
			}

			if (ImGui::ColorEdit3("leafColorA", &leafInfo->leafColorA.x)) {
				registry_->AddComponent(entity, DirtyLeafInfo{});
			}

			if (ImGui::ColorEdit3("leafColorB", &leafInfo->leafColorB.x)) {
				registry_->AddComponent(entity, DirtyLeafInfo{});
			}

			if (ImGui::ColorEdit3("veinColor", &leafInfo->veinColor.x)) {
				registry_->AddComponent(entity, DirtyLeafInfo{});
			}

			if (ImGui::Button("Reset")) {
				*leafInfo = LeafInfo{};
				registry_->AddComponent(entity, DirtyLeafInfo{});
			}
		}
		ImGui::TreePop();
	}
#endif // USE_IMGUI
}