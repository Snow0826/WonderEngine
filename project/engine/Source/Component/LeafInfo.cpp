#include "LeafInfo.h"
#include "EntityComponentSystem.h"
#include "GPUDataIndexPool.h"

#ifdef USE_IMGUI
#include <imgui.h>
#endif // USE_IMGUI

void LeafInfoSystem::TransferLeafInfo(GPUDataIndexPool<LeafInfoForGPU> &pool) {
	registry_->ForEach<LeafInfoForGPU, Index<LeafInfoForGPU>>([&](Entity entity, LeafInfoForGPU *leafInfo, Index<LeafInfoForGPU> *index) {
		pool.Update(*index, *leafInfo);
		}, exclude<Disabled>());
}

LeafInfoForGPU LeafInfoSystem::LeafInfoForCPUToLeafInfoForGPU(const LeafInfoForCPU &leafInfoForCPU) {
	return LeafInfoForGPU{
		.uvScaleX = leafInfoForCPU.uvScaleX,
		.tipA = leafInfoForCPU.tipA,
		.tipB = leafInfoForCPU.tipB,
		.upperControlA = leafInfoForCPU.upperControlA,
		.upperControlB = leafInfoForCPU.upperControlB,
		.lowerControlA = leafInfoForCPU.lowerControlA,
		.lowerControlB = leafInfoForCPU.lowerControlB,
		.veinA = leafInfoForCPU.veinA,
		.veinB = leafInfoForCPU.veinB,
		.veinControlA = leafInfoForCPU.veinControlA,
		.veinControlB = leafInfoForCPU.veinControlB,
		.minVeinWidth = leafInfoForCPU.minVeinWidth,
		.maxVeinWidth = leafInfoForCPU.maxVeinWidth,
		.leafColorA = leafInfoForCPU.leafColorA,
		.leafColorB = leafInfoForCPU.leafColorB,
		.veinColor = leafInfoForCPU.veinColor,
	};
}

void LeafInfoInspector::Draw([[maybe_unused]] Entity entity) {
#ifdef USE_IMGUI
	if (ImGui::TreeNode("LeafInfo")) {
		if (auto leafInfo = registry_->GetComponent<LeafInfoForCPU>(entity)) {
			bool edited = false;
			if (ImGui::DragFloat("uvScaleX", &leafInfo->uvScaleX)) {
				edited = true;
			}

			if (ImGui::DragFloat2("tipA", &leafInfo->tipA.x)) {
				edited = true;
			}

			if (ImGui::DragFloat2("tipB", &leafInfo->tipB.x)) {
				edited = true;
			}

			if (ImGui::DragFloat2("upperControlA", &leafInfo->upperControlA.x)) {
				edited = true;
			}

			if (ImGui::DragFloat2("upperControlB", &leafInfo->upperControlB.x)) {
				edited = true;
			}

			if (ImGui::DragFloat2("lowerControlA", &leafInfo->lowerControlA.x)) {
				edited = true;
			}

			if (ImGui::DragFloat2("lowerControlB", &leafInfo->lowerControlB.x)) {
				edited = true;
			}

			if (ImGui::DragFloat2("veinA", &leafInfo->veinA.x)) {
				edited = true;
			}

			if (ImGui::DragFloat2("veinB", &leafInfo->veinB.x)) {
				edited = true;
			}

			if (ImGui::DragFloat2("veinControlA", &leafInfo->veinControlA.x)) {
				edited = true;
			}

			if (ImGui::DragFloat2("veinControlB", &leafInfo->veinControlB.x)) {
				edited = true;
			}

			if (ImGui::DragFloat("minVeinWidth", &leafInfo->minVeinWidth)) {
				edited = true;
			}

			if (ImGui::DragFloat2("maxVeinWidth", &leafInfo->maxVeinWidth)) {
				edited = true;
			}

			if (ImGui::ColorEdit3("leafColorA", &leafInfo->leafColorA.x)) {
				edited = true;
			}

			if (ImGui::ColorEdit3("leafColorB", &leafInfo->leafColorB.x)) {
				edited = true;
			}

			if (ImGui::ColorEdit3("veinColor", &leafInfo->veinColor.x)) {
				edited = true;
			}

			if (ImGui::Button("Reset")) {
				*leafInfo = LeafInfoForCPU{};
				edited = true;
			}

			if (edited) {
				LeafInfoForGPU leafInfoForGPU = LeafInfoSystem::LeafInfoForCPUToLeafInfoForGPU(*leafInfo);
				registry_->AddComponent(entity, leafInfoForGPU);
			}
		}
		ImGui::TreePop();
	}
#endif // USE_IMGUI
}