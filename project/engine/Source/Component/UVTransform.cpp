#include "UVTransform.h"
#include "EntityComponentSystem.h"
#include "Material.h"

#ifdef USE_IMGUI
#include <imgui.h>
#endif // USE_IMGUI

void UVTransformInspector::Draw([[maybe_unused]] Entity entity) {
#ifdef USE_IMGUI
	if (ImGui::TreeNode("UVTransform")) {
		if (auto uvTransform = registry_->GetComponent<UVTransform>(entity)) {
			bool edited = false;
			if (ImGui::DragFloat3("scale", &uvTransform->scale.x, 0.01f, std::numeric_limits<float>::lowest(), std::numeric_limits<float>::max())) {
				edited = true;
			}

			if (ImGui::SliderAngle("rotateX", &uvTransform->rotate.x)) {
				edited = true;
			}

			if (ImGui::SliderAngle("rotateY", &uvTransform->rotate.y)) {
				edited = true;
			}

			if (ImGui::SliderAngle("rotateZ", &uvTransform->rotate.z)) {
				edited = true;
			}

			if (ImGui::DragFloat3("translate", &uvTransform->translate.x, 0.01f, std::numeric_limits<float>::lowest(), std::numeric_limits<float>::max())) {
				edited = true;
			}

			if (ImGui::Button("Reset")) {
				*uvTransform = UVTransform{};
				edited = true;
			}

			if (edited) {
				MaterialForGPU materialForGPU;
				if (auto material = registry_->GetComponent<MaterialForCPU>(entity)) {
					materialForGPU = MaterialSystem::MaterialForCPUToMaterialForGPU(*material);
				}
				materialForGPU.uvTransformMatrix = MakeAffineMatrix(uvTransform->scale, uvTransform->rotate, uvTransform->translate);
				registry_->AddComponent(entity, materialForGPU);
			}
		}
		ImGui::TreePop();
	}
#endif // USE_IMGUI
}