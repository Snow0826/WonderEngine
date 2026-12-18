#include "EntityManager.h"
#include "EntityComponentSystem.h"
#include "EntityName.h"
#include "World.h"
#include "GPUDataIndexPool.h"
#include "RangeAllocator.h"
#include "Model.h"
#include "Primitive.h"
#include "Transform.h"
#include "Material.h"
#include "LeafInfo.h"
#include "InstanceData.h"
#include "DrawMeshData.h"
#include "TreeGenerator.h"
#include <cassert>
#include <limits>
#include <stdexcept>

Entity EntityManager::CreateModelEntity(const Model &model) {
	ModelAsset *modelAsset = modelManager_->FindModel(model.name);
	if (!modelAsset || modelAsset->modelData.meshes.empty()) {
		throw std::runtime_error("Model mesh not found");
	}
	std::string meshName = modelAsset->modelData.meshes.back().meshName;
	Entity entity = registry_->GenerateEntity();
	if (!AttachDrawMeshData(entity, meshName)) {
		registry_->DestroyEntity(entity);
		throw std::runtime_error("Failed to allocate model mesh data");
	}
	registry_->AddComponent(entity, EntityName{ .value = "Model" + std::to_string(modelEntityCounter_++) });
	registry_->AddComponent(entity, model);
	return entity;
}

Entity EntityManager::CreatePrimitiveEntity(const Primitive &primitive) {
	Entity entity = registry_->GenerateEntity();
	if (!AttachDrawMeshData(entity, primitive.meshName)) {
		registry_->DestroyEntity(entity);
		throw std::runtime_error("Failed to allocate primitive mesh data");
	}
	registry_->AddComponent(entity, EntityName{ .value = "Primitive" + std::to_string(primitiveEntityCounter_++) });
	registry_->AddComponent(entity, primitive);
	return entity;
}

Entity EntityManager::CreateMaterialEntity(const Material &material) {
	Entity entity = registry_->GenerateEntity();
	registry_->AddComponent(entity, EntityName{ .value = "Material" + std::to_string(materialEntityCounter_++) });
	registry_->AddComponent(entity, material);
	registry_->AddComponent(entity, gpuDataPools_->materialPool->Allocator(material));
	return entity;
}

Entity EntityManager::CreateLeafInfoEntity(const LeafInfo &leafInfo) {
	Entity entity = registry_->GenerateEntity();
	registry_->AddComponent(entity, EntityName{ .value = "LeafInfo" + std::to_string(leafInfoEntityCounter_++) });
	registry_->AddComponent(entity, leafInfo);
	registry_->AddComponent(entity, gpuDataPools_->leafInfoPool->Allocator(leafInfo));
	return entity;
}

Entity EntityManager::CreateBranchEntity(const Primitive &primitive, Entity materialEntity, const Vector3 &position) {
	auto materialIndex = registry_->GetComponent<Index<Material>>(materialEntity);
	assert(materialIndex);

	QuaternionTransform transform{ .translate = position };
	Index<TransformData> transformIndex = gpuDataPools_->transformDataPool->Allocator(TransformSystem::QuaternionTransformToTransformData(transform, false));
	InstanceData instanceData{ .transformIndex = transformIndex.value, .materialIndex = materialIndex->value };
	Entity entity = registry_->GenerateEntity();
	registry_->AddComponent(entity, EntityName{ .value = "Branch" + std::to_string(branchEntityCounter_++) });
	registry_->AddComponent(entity, MeshType::kBranch);
	registry_->AddComponent(entity, BlendMode::kBlendModeNone);
	registry_->AddComponent(entity, transform);
	registry_->AddComponent(entity, transformIndex);
	registry_->AddComponent(entity, instanceData);
	registry_->AddComponent(entity, gpuDataPools_->instanceDataPool->Allocator(instanceData));
	registry_->AddComponent(entity, primitive);
	registry_->AddComponent(entity, UseCulling{});
	registry_->AddComponent(entity, ObjectHandle{});
	return entity;
}

Entity EntityManager::CreateLeafEntity(const Primitive &primitive, Entity materialEntity, Entity leafInfoEntity, const Vector3 &position, const Quaternion &rotation, Entity branchEntity, uint32_t leafCount) {
	auto materialIndex = registry_->GetComponent<Index<Material>>(materialEntity);
	assert(materialIndex);

	auto leafInfoIndex = registry_->GetComponent<Index<LeafInfo>>(leafInfoEntity);
	assert(leafInfoIndex);

	QuaternionTransform transform{ .scale = { 0.2f, 0.2f, 0.2f }, .rotate = rotation, .translate = position };
	Index<TransformData> transformIndex = gpuDataPools_->transformDataPool->Allocator(TransformSystem::QuaternionTransformToTransformData(transform, false));
	InstanceData instanceData{ .transformIndex = transformIndex.value, .materialIndex = materialIndex->value, .leafInfoIndex = leafInfoIndex->value };
	Entity entity = registry_->GenerateEntity();
	registry_->AddComponent(entity, EntityName{ .value = "Leaf" + std::to_string(leafEntityCounter_++) });
	registry_->AddComponent(entity, MeshType::kLeaf);
	registry_->AddComponent(entity, BlendMode::kBlendModeNormal);
	registry_->AddComponent(entity, transform);
	registry_->AddComponent(entity, transformIndex);
	registry_->AddComponent(entity, instanceData);
	registry_->AddComponent(entity, gpuDataPools_->instanceDataPool->Allocator(instanceData));
	registry_->AddComponent(entity, primitive);
	registry_->AddComponent(entity, UseCulling{});
	registry_->AddComponent(entity, SubObjectData{ .parentEntity = branchEntity, .instanceCount = leafCount });
	return entity;
}

void EntityManager::DestroyEntity(Entity entity) {
	if (auto transformIndex = registry_->GetComponent<Index<TransformData>>(entity)) {
		gpuDataPools_->transformDataPool->Free(*transformIndex);
	}

	if (auto materialIndex = registry_->GetComponent<Index<Material>>(entity)) {
		gpuDataPools_->materialPool->Free(*materialIndex);
	}

	if (auto leafInfoIndex = registry_->GetComponent<Index<LeafInfo>>(entity)) {
		gpuDataPools_->leafInfoPool->Free(*leafInfoIndex);
	}

	if (auto instanceDataIndex = registry_->GetComponent<Index<InstanceData>>(entity)) {
		gpuDataPools_->instanceDataPool->Free(*instanceDataIndex);
	}

	if (auto meshInfoForAABBIndex = registry_->GetComponent<Index<MeshInfoForAABB>>(entity)) {
		const MeshInfoForAABB info = gpuDataPools_->meshInfoForAABBPool->GetData(*meshInfoForAABBIndex);
		gpuDataPools_->vertexDataForAABBPool->Free({ .offset = info.vertexOffset, .count = info.vertexCount });
		gpuDataPools_->meshInfoForAABBPool->Free(*meshInfoForAABBIndex);
	}

	if (auto drawMeshDataIndex = registry_->GetComponent<Index<DrawMeshData>>(entity)) {
		gpuDataPools_->drawMeshDataPool->Free(*drawMeshDataIndex);
	}
	
	registry_->DestroyEntity(entity);
}

bool EntityManager::AttachDrawMeshData(Entity entity, const std::string &meshName) {
	DrawMeshDataSystem system{ registry_, modelManager_, meshManager_ };
	const auto vertices = system.MakeVertexDataForAABB(meshName);
	const Range vertexRange = gpuDataPools_->vertexDataForAABBPool->Allocator(vertices);
	if (!vertexRange.IsValid()) {
		return false;
	}

	const Index<DrawMeshData> drawIndex = gpuDataPools_->drawMeshDataPool->Allocator(system.MakeDrawMeshData(meshName));
	if (drawIndex.value == std::numeric_limits<uint32_t>::max()) {
		gpuDataPools_->vertexDataForAABBPool->Free(vertexRange);
		return false;
	}

	const Index<MeshInfoForAABB> meshIndex = gpuDataPools_->meshInfoForAABBPool->Allocator(
		system.MakeMeshInfoForAABB(meshName, vertexRange.offset, drawIndex.value));
	if (meshIndex.value == std::numeric_limits<uint32_t>::max()) {
		gpuDataPools_->drawMeshDataPool->Free(drawIndex);
		gpuDataPools_->vertexDataForAABBPool->Free(vertexRange);
		return false;
	}

	registry_->AddComponent(entity, meshIndex);
	registry_->AddComponent(entity, drawIndex);
	return true;
}