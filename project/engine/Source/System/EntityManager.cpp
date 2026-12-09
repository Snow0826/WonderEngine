#include "EntityManager.h"
#include "EntityComponentSystem.h"
#include "World.h"
#include "GPUDataPool.h"
#include "Transform.h"
#include "InstanceData.h"
#include "Material.h"
#include "Primitive.h"
#include "TreeGenerator.h"
#include <cassert>

uint32_t EntityManager::CreateMaterialEntity(uint32_t textureHandle) {
	Material material{ .textureHandle = textureHandle, .environmentCoefficient = 0.0f };
	uint32_t entity = registry_->GenerateEntity();
	registry_->AddComponent(entity, material);
	registry_->AddComponent(entity, gpuDataPools_->materialPool->Allocator(material));
	return entity;
}

uint32_t EntityManager::CreateBranchEntity(const Primitive &primitive, uint32_t materialEntity, const Vector3 &position) {
	auto materialIndex = registry_->GetComponent<Index<Material>>(materialEntity);
	assert(materialIndex);

	QuaternionTransform transform{ .translate = position };
	Index<TransformData> transformIndex = gpuDataPools_->transformDataPool->Allocator(TransformSystem::QuaternionTransformToTransformData(transform, false));
	InstanceData instanceData{ .transformIndex = transformIndex.value, .materialIndex = materialIndex->value };
	uint32_t entity = registry_->GenerateEntity();
	registry_->AddComponent(entity, Name{ .value = "Branch" + std::to_string(branchEntityCounter_++) });
	registry_->AddComponent(entity, MeshType::kBranch);
	registry_->AddComponent(entity, BlendMode::kBlendModeNone);
	registry_->AddComponent(entity, DirtyIndirectCommandData{});
	registry_->AddComponent(entity, transform);
	registry_->AddComponent(entity, transformIndex);
	registry_->AddComponent(entity, instanceData);
	registry_->AddComponent(entity, gpuDataPools_->instanceDataPool->Allocator(instanceData));
	registry_->AddComponent(entity, primitive);
	registry_->AddComponent(entity, UseCulling{});
	registry_->AddComponent(entity, ObjectHandle{});
	return entity;
}

uint32_t EntityManager::CreateLeafEntity(const Primitive &primitive, uint32_t materialEntity, const Vector3 &position, const Quaternion &rotation, uint32_t branchEntity, uint32_t leafCount) {
	auto materialIndex = registry_->GetComponent<Index<Material>>(materialEntity);
	assert(materialIndex);

	QuaternionTransform transform{ .scale = { 0.1f, 0.1f, 0.1f }, .rotate = rotation, .translate = position };
	Index<TransformData> transformIndex = gpuDataPools_->transformDataPool->Allocator(TransformSystem::QuaternionTransformToTransformData(transform, true));
	InstanceData instanceData{ .transformIndex = transformIndex.value, .materialIndex = materialIndex->value };
	uint32_t entity = registry_->GenerateEntity();
	registry_->AddComponent(entity, Name{ .value = "Leaf" + std::to_string(leafEntityCounter_++) });
	registry_->AddComponent(entity, MeshType::kLeaf);
	registry_->AddComponent(entity, BlendMode::kBlendModeNormal);
	registry_->AddComponent(entity, DirtyIndirectCommandData{});
	registry_->AddComponent(entity, transform);
	registry_->AddComponent(entity, transformIndex);
	registry_->AddComponent(entity, instanceData);
	registry_->AddComponent(entity, gpuDataPools_->instanceDataPool->Allocator(instanceData));
	registry_->AddComponent(entity, primitive);
	registry_->AddComponent(entity, UseCulling{});
	registry_->AddComponent(entity, EnableBillboard{});
	registry_->AddComponent(entity, SubObjectData{ .parentEntity = branchEntity, .instanceCount = leafCount });
	return entity;
}

void EntityManager::DestroyEntity(uint32_t entity) {
	auto transformIndex = registry_->GetComponent<Index<TransformData>>(entity);
	auto materialIndex = registry_->GetComponent<Index<Material>>(entity);
	auto instanceDataIndex = registry_->GetComponent<Index<InstanceData>>(entity);
	assert(transformIndex && materialIndex && instanceDataIndex);
	gpuDataPools_->transformDataPool->Free(*transformIndex);
	gpuDataPools_->materialPool->Free(*materialIndex);
	gpuDataPools_->instanceDataPool->Free(*instanceDataIndex);
	registry_->RemoveAllComponents(entity);
}