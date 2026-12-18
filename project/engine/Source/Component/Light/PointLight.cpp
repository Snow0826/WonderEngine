#include "PointLight.h"
#include "EntityComponentSystem.h"

#ifdef USE_IMGUI
#include <imgui.h>
#endif // USE_IMGUI

void PointLightInspector::Draw([[maybe_unused]] Entity entity) {
#ifdef USE_IMGUI
	if (ImGui::TreeNode("PointLight")) {
		if (auto pointLight = registry_->GetComponent<PointLight>(entity)) {
			ImGui::ColorEdit4("color", &pointLight->color.x);
			ImGui::DragFloat3("position", &pointLight->position.x, 0.01f, std::numeric_limits<float>::lowest(), std::numeric_limits<float>::max());
			ImGui::DragFloat("intensity", &pointLight->intensity, 0.01f, 0.0f, std::numeric_limits<float>::max());
			ImGui::DragFloat("radius", &pointLight->radius, 0.01f, 0.0f, std::numeric_limits<float>::max());
			ImGui::DragFloat("decay", &pointLight->decay, 0.01f, 0.0f, std::numeric_limits<float>::max());

			if (ImGui::Button("Reset")) {
				*pointLight = PointLight{};
			}
		}

		ImGui::TreePop();
	}
#endif // USE_IMGUI
}