#include "InstanceData.h"
#include "EntityComponentSystem.h"
#include "GPUDataPool.h"

#ifdef USE_IMGUI
#include <imgui.h>
#endif // USE_IMGUI

void InstanceDataSystem::TransferInstanceData(GPUDataPool<InstanceData> &pool) {
	registry_->ForEach<InstanceData, Index<InstanceData>, DirtyInstanceData>([&](uint32_t entity, InstanceData *instanceData, Index<InstanceData> *index, DirtyInstanceData *dirtyInstanceData) {
		pool.Update(*index, *instanceData);
		}, exclude<Disabled>());
}

void InstanceDataInspector::Draw([[maybe_unused]] uint32_t entity) {
#ifdef USE_IMGUI
	if (ImGui::TreeNode("InstanceData")) {
		InstanceData *instanceData = registry_->GetComponent<InstanceData>(entity);
		if (instanceData) {
			if (ImGui::InputScalar("transformIndex", ImGuiDataType_U32, &instanceData->transformIndex)) {
				registry_->AddComponent(entity, DirtyInstanceData{});
			}

			if (ImGui::InputScalar("materialIndex", ImGuiDataType_U32, &instanceData->materialIndex)) {
				registry_->AddComponent(entity, DirtyInstanceData{});
			}
		}
		ImGui::TreePop();
	}
#endif // USE_IMGUI
}
