#include "PlaneRenderer.h"
#include "EntityComponentSystem.h"
#include "DebugRenderer.h"
#include "Collision.h"

#ifdef USE_IMGUI
#include <imgui.h>
#endif // USE_IMGUI

void PlaneRenderSystem::Update() {
#ifdef DRAW_LINE
	registry_->ForEach<Collision::Plane, PlaneRenderer>([&](Entity entity, Collision::Plane *plane, PlaneRenderer *planeRenderer) {
		debugRenderer_->AddPlane(*plane);
		}, exclude<Disabled>());
#endif // DRAW_LINE
}

void PlaneInspector::Draw([[maybe_unused]] Entity entity) {
#ifdef USE_IMGUI
	if (ImGui::TreeNode("Plane")) {
		if (auto plane = registry_->GetComponent<Collision::Plane>(entity)) {
			ImGui::DragFloat3("normal", &plane->normal.x, 0.01f, std::numeric_limits<float>::lowest(), std::numeric_limits<float>::max());
			ImGui::DragFloat("distance", &plane->distance, 0.01f, std::numeric_limits<float>::lowest(), std::numeric_limits<float>::max());
			plane->normal = plane->normal.normalized();
		}
		ImGui::TreePop();
	}
#endif // USE_IMGUI
}