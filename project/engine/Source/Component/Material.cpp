#include "Material.h"
#include "EntityComponentSystem.h"
#include "UVTransform.h"
#include "GPUDataPool.h"
#include <string>

#ifdef USE_IMGUI
#include <imgui.h>
#endif // USE_IMGUI

void MaterialSystem::TransferMaterial(GPUDataPool<Material> &pool) {
	registry_->ForEach<Material, Index<Material>, DirtyMaterial>([&](uint32_t entity, Material *material, Index<Material> *index, DirtyMaterial *dirtyMaterial) {
		if (auto uvTransform = registry_->GetComponent<UVTransform>(entity)) {
			material->uvTransformMatrix = MakeAffineMatrix(uvTransform->scale, uvTransform->rotate, uvTransform->translate);
		}
		pool.Update(*index, *material);
		}, exclude<Disabled>());
}

void MaterialInspector::Draw([[maybe_unused]] uint32_t entity) {
#ifdef USE_IMGUI
	if (ImGui::TreeNode("Material")) {
		Material *material = registry_->GetComponent<Material>(entity);
		if (material) {
			if (ImGui::ColorEdit4("color", &material->color.x)) {
				registry_->AddComponent(entity, DirtyMaterial{});
			}

			if (ImGui::InputScalar("textureHandle", ImGuiDataType_U32, &material->textureHandle)) {
				registry_->AddComponent(entity, DirtyMaterial{});
			}

			if (ImGui::Checkbox("enableLighting", reinterpret_cast<bool *>(&material->enableLighting))) {
				registry_->AddComponent(entity, DirtyMaterial{});
			}

			if (ImGui::Checkbox("enableFlipV", reinterpret_cast<bool *>(&material->enableFlipV))) {
				registry_->AddComponent(entity, DirtyMaterial{});
			}

			if (ImGui::Checkbox("enableMipmaps", reinterpret_cast<bool *>(&material->enableMipmaps))) {
				registry_->AddComponent(entity, DirtyMaterial{});
			}

			if (ImGui::TreeNode("UVTransformMatrix")) {
				for (size_t i = 0; i < 4; i++) {
					if (ImGui::DragFloat4(("Row " + std::to_string(i)).c_str(), &material->uvTransformMatrix.m[i][0], 0.001f, std::numeric_limits<float>::lowest(), std::numeric_limits<float>::max())) {
						registry_->AddComponent(entity, DirtyMaterial{});
					}
				}
				ImGui::TreePop();
			}

			if (ImGui::DragFloat("shininess", &material->shininess, 0.1f, 0.0f, std::numeric_limits<float>::max())) {
				registry_->AddComponent(entity, DirtyMaterial{});
			}

			if (ImGui::ColorEdit3("specular", &material->specular.x)) {
				registry_->AddComponent(entity, DirtyMaterial{});
			}

			if (ImGui::DragFloat("environmentCoefficient", &material->environmentCoefficient, 0.1f, 0.0f, std::numeric_limits<float>::max())) {
				registry_->AddComponent(entity, DirtyMaterial{});
			}

			if (ImGui::Button("Reset")) {
				*material = Material{};
				registry_->AddComponent(entity, DirtyMaterial{});
			}
		}
		ImGui::TreePop();
	}
#endif // USE_IMGUI
}