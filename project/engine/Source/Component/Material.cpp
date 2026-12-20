#include "Material.h"
#include "EntityComponentSystem.h"
#include "UVTransform.h"
#include "GPUDataIndexPool.h"

#ifdef USE_IMGUI
#include <imgui.h>
#endif // USE_IMGUI

void MaterialSystem::TransferMaterial(GPUDataIndexPool<MaterialForGPU> &pool) {
	registry_->ForEach<MaterialForGPU, Index<MaterialForGPU>>([&](Entity entity, MaterialForGPU *material, Index<MaterialForGPU> *index) {
		pool.Update(*index, *material);
		}, exclude<Disabled>());
}

MaterialForGPU MaterialSystem::MaterialForCPUToMaterialForGPU(const MaterialForCPU &materialForCPU) {
	return MaterialForGPU{
		.color = materialForCPU.color,
		.textureHandle = materialForCPU.textureHandle,
		.enableLighting = materialForCPU.enableLighting,
		.enableFlipV = materialForCPU.enableFlipV,
		.enableMipmaps = materialForCPU.enableMipmaps,
		.shininess = materialForCPU.shininess,
		.specular = materialForCPU.specular,
		.environmentCoefficient = materialForCPU.environmentCoefficient,
	};
}

void MaterialInspector::Draw([[maybe_unused]] Entity entity) {
#ifdef USE_IMGUI
	if (ImGui::TreeNode("Material")) {
		if (auto material = registry_->GetComponent<MaterialForCPU>(entity)) {
			bool edited = false;
			if (ImGui::ColorEdit4("color", &material->color.x)) {
				edited = true;
			}

			if (ImGui::InputScalar("textureHandle", ImGuiDataType_U32, &material->textureHandle)) {
				edited = true;
			}

			if (ImGui::Checkbox("enableLighting", reinterpret_cast<bool *>(&material->enableLighting))) {
				edited = true;
			}

			if (ImGui::Checkbox("enableFlipV", reinterpret_cast<bool *>(&material->enableFlipV))) {
				edited = true;
			}

			if (ImGui::Checkbox("enableMipmaps", reinterpret_cast<bool *>(&material->enableMipmaps))) {
				edited = true;
			}

			if (ImGui::DragFloat("shininess", &material->shininess, 0.1f, 0.0f, std::numeric_limits<float>::max())) {
				edited = true;
			}

			if (ImGui::ColorEdit3("specular", &material->specular.x)) {
				edited = true;
			}

			if (ImGui::DragFloat("environmentCoefficient", &material->environmentCoefficient, 0.1f, 0.0f, std::numeric_limits<float>::max())) {
				edited = true;
			}

			if (ImGui::Button("Reset")) {
				*material = MaterialForCPU{};
				edited = true;
			}

			if (edited) {
				MaterialForGPU materialForGPU = MaterialSystem::MaterialForCPUToMaterialForGPU(*material);
				if (auto uvTransform = registry_->GetComponent<UVTransform>(entity)) {
					materialForGPU.uvTransformMatrix = MakeAffineMatrix(uvTransform->scale, uvTransform->rotate, uvTransform->translate);
				}
				registry_->AddComponent(entity, materialForGPU);
			}
		}
		ImGui::TreePop();
	}
#endif // USE_IMGUI
}