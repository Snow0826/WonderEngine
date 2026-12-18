#include "DirectionalLight.h"
#include "EntityComponentSystem.h"

#ifdef USE_IMGUI
#include <imgui.h>
#endif // USE_IMGUI

void DirectionalLightInspector::Draw([[maybe_unused]] Entity entity) {
#ifdef USE_IMGUI
	if (ImGui::TreeNode("DirectionalLight")) {
		if (auto directionalLight = registry_->GetComponent<DirectionalLight>(entity)) {
			ImGui::ColorEdit4("color", &directionalLight->color.x);
			ImGui::DragFloat3("direction", &directionalLight->direction.x, 0.01f, -1.0f, 1.0f);
			ImGui::DragFloat("intensity", &directionalLight->intensity, 0.01f, 0.0f, std::numeric_limits<float>::max());
			directionalLight->direction = directionalLight->direction.normalized();

			if (ImGui::Button("Reset")) {
				*directionalLight = DirectionalLight{};
			}
		}
		ImGui::TreePop();
	}
#endif // USE_IMGUI
}