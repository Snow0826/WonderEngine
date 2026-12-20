#include "EntityName.h"
#include "EntityComponentSystem.h"

#ifdef USE_IMGUI
#include <imgui.h>
#include <imgui_stdlib.h>
#endif // USE_IMGUI

void EntityNameInspector::Draw([[maybe_unused]] Entity entity) {
#ifdef USE_IMGUI
	if (auto entityName = registry_->GetComponent<EntityName>(entity)) {
		ImGui::InputText("EntityName", &entityName->value);
	}
#endif // USE_IMGUI
}