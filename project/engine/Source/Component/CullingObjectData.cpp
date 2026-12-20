#include "CullingObjectData.h"
#include "EntityComponentSystem.h"
#include "GPUDataIndexPool.h"

void CullingObjectDataSystem::TransferCullingObjectData(GPUDataIndexPool<CullingObjectData> &pool) {
	registry_->ForEach<CullingObjectData, Index<CullingObjectData>>([&](Entity entity, CullingObjectData *cullingObjectData, Index<CullingObjectData> *index) {
		pool.Update(*index, *cullingObjectData);
		}, exclude<Disabled>());
}