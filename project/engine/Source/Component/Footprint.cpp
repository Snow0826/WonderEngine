#include "Footprint.h"
#include "EntityComponentSystem.h"

#ifdef USE_IMGUI
#include <imgui.h>
#endif // USE_IMGUI

Footprint FootprintManager::CreateFootprint(Entity entity, const Vector4 &color) {
	Footprint footprint{ .id = static_cast<uint32_t>(entities_.size()), .color = color };
	entities_.emplace_back(entity);
	return footprint;
}

void FootprintManager::RemoveFootprint(Entity entity) {
	auto footprint = registry_->GetComponent<Footprint>(entity);
	auto lastFootprint = registry_->GetComponent<Footprint>(entities_.back());
	if (!footprint || !lastFootprint) {
		return;
	}

	// 最後尾のフットプリントと入れ替える
	if (entity != entities_.back()) {
		entities_[footprint->id] = entities_.back();
		lastFootprint->id = footprint->id;
	}

	entities_.pop_back();
}

void FootprintManager::RemoveOnceFootprint() {
	registry_->ForEach<OnceFootprint>([this](Entity entity, OnceFootprint *onceFootprint) {
		RemoveFootprint(entity);
		});

	registry_->ClearComponent<OnceFootprint>();
}

void FootprintManager::Debug() const {
#ifdef USE_IMGUI
	ImGui::Text("Footprint Count: %zu", entities_.size());
#endif // USE_IMGUI
}

void FootprintInspector::Draw([[maybe_unused]] Entity entity) {
#ifdef USE_IMGUI
	if (ImGui::TreeNode("Footprint")) {
		if (auto footprint = registry_->GetComponent<Footprint>(entity)) {
			ImGui::Text("ID: %u", footprint->id);
			ImGui::ColorEdit4("Color", &footprint->color.x);

			if (ImGui::Button("Reset")) {
				*footprint = Footprint{};
			}
		}
		ImGui::TreePop();
	}
#endif // USE_IMGUI
}