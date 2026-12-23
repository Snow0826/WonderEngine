#include "InstanceData.h"
#include "EntityComponentSystem.h"
#include "GPUDataIndexPool.h"

#ifdef USE_IMGUI
#include <imgui.h>
#endif // USE_IMGUI

void InstanceDataSystem::TransferInstanceData(GPUDataIndexPool<InstanceDataForGPU> &pool) {
	registry_->ForEach<InstanceDataForGPU, Index<InstanceDataForGPU>>([&](Entity entity, InstanceDataForGPU *instanceData, Index<InstanceDataForGPU> *index) {
		pool.Update(*index, *instanceData);
		}, exclude<Disabled>());
}

InstanceDataForGPU InstanceDataSystem::InstanceDataForCPUToInstanceDataForGPU(const InstanceDataForCPU &instanceDataForCPU) {
	auto transformIndex = registry_->GetComponent<Index<TransformData>>(instanceDataForCPU.transformEntity);
	auto parentTransformIndex = registry_->GetComponent<Index<TransformData>>(instanceDataForCPU.parentTransformEntity);
	auto materialIndex = registry_->GetComponent<Index<MaterialForGPU>>(instanceDataForCPU.materialEntity);
	auto leafInfoIndex = registry_->GetComponent<Index<LeafInfoForGPU>>(instanceDataForCPU.leafInfoEntity);
	return InstanceDataForGPU{
		.transformIndex = transformIndex ? transformIndex->value : std::numeric_limits<uint32_t>::max(),
		.parentTransformIndex = parentTransformIndex ? parentTransformIndex->value : std::numeric_limits<uint32_t>::max(),
		.materialIndex = materialIndex ? materialIndex->value : std::numeric_limits<uint32_t>::max(),
		.leafInfoIndex = leafInfoIndex ? leafInfoIndex->value : std::numeric_limits<uint32_t>::max(),
	};
}

void InstanceDataInspector::Draw([[maybe_unused]] Entity entity) {
#ifdef USE_IMGUI
	if (ImGui::TreeNode("InstanceData")) {
		if (auto instanceData = registry_->GetComponent<InstanceDataForCPU>(entity)) {
			bool edited = false;
			if (ImGui::InputScalar("transformEntity", ImGuiDataType_U64, &instanceData->transformEntity)) {
				edited = true;
			}

			if (ImGui::InputScalar("materialEntity", ImGuiDataType_U64, &instanceData->materialEntity)) {
				edited = true;
			}

			if (ImGui::InputScalar("leafInfoEntity", ImGuiDataType_U64, &instanceData->leafInfoEntity)) {
				edited = true;
			}

			if (ImGui::Button("Reset")) {
				*instanceData = InstanceDataForCPU{};
				edited = true;
			}

			if (edited) {
				InstanceDataSystem instanceDataSystem{ registry_ };
				InstanceDataForGPU instanceDataForGPU = instanceDataSystem.InstanceDataForCPUToInstanceDataForGPU(*instanceData);
				registry_->AddComponent(entity, instanceDataForGPU);
			}
		}
		ImGui::TreePop();
	}
#endif // USE_IMGUI
}