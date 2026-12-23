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
#include "CullingObjectData.h"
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
	return entity;
}

Entity EntityManager::CreatePrimitiveEntity(const Primitive &primitive) {
	Entity entity = registry_->GenerateEntity();
	if (!AttachDrawMeshData(entity, primitive.meshName)) {
		registry_->DestroyEntity(entity);
		throw std::runtime_error("Failed to allocate primitive mesh data");
	}

	registry_->AddComponent(entity, EntityName{ .value = "Primitive" + std::to_string(primitiveEntityCounter_++) });
	return entity;
}

Entity EntityManager::CreateEulerTransformEntity(const EulerTransform &eulerTransform) {
	Entity entity = registry_->GenerateEntity();
	registry_->AddComponent(entity, EntityName{ .value = "EulerTransform" + std::to_string(eulerTransformEntityCounter_++) });
	registry_->AddComponent(entity, gpuDataPools_->transformDataPool->Allocator(TransformSystem::EulerTransformToTransformData(eulerTransform, false)));
	return entity;
}

Entity EntityManager::CreateQuaternionTransformEntity(const QuaternionTransform &quaternionTransform) {
	Entity entity = registry_->GenerateEntity();
	registry_->AddComponent(entity, EntityName{ .value = "QuaternionTransform" + std::to_string(quaternionTransformEntityCounter_++) });
	registry_->AddComponent(entity, gpuDataPools_->transformDataPool->Allocator(TransformSystem::QuaternionTransformToTransformData(quaternionTransform, false)));
	return entity;
}

Entity EntityManager::CreateMaterialEntity(const MaterialForCPU &material) {
	Entity entity = registry_->GenerateEntity();
	registry_->AddComponent(entity, EntityName{ .value = "Material" + std::to_string(materialEntityCounter_++) });
	registry_->AddComponent(entity, gpuDataPools_->materialPool->Allocator(MaterialSystem::MaterialForCPUToMaterialForGPU(material)));
	return entity;
}

Entity EntityManager::CreateLeafInfoEntity(const LeafInfoForCPU &leafInfo) {
	Entity entity = registry_->GenerateEntity();
	registry_->AddComponent(entity, EntityName{ .value = "LeafInfo" + std::to_string(leafInfoEntityCounter_++) });
	registry_->AddComponent(entity, gpuDataPools_->leafInfoPool->Allocator(LeafInfoSystem::LeafInfoForCPUToLeafInfoForGPU(leafInfo)));
	return entity;
}

Entity EntityManager::CreateInstanceDataEntity(const InstanceDataForCPU &instanceData) {
	InstanceDataSystem system{ registry_ };
	Entity entity = registry_->GenerateEntity();
	registry_->AddComponent(entity, EntityName{ .value = "InstanceData" + std::to_string(instanceDataEntityCounter_++) });
	registry_->AddComponent(entity, gpuDataPools_->instanceDataPool->Allocator(system.InstanceDataForCPUToInstanceDataForGPU(instanceData)));
	return entity;
}

Entity EntityManager::CreateTreeEntity(const CullingObjectDataConfig &config) {
	auto drawMeshDataIndex = registry_->GetComponent<Index<DrawMeshData>>(config.drawMeshDataEntity);
	assert(drawMeshDataIndex && "DrawMeshData entity does not have DrawMeshData component");
	auto instanceDataIndex = registry_->GetComponent<Index<InstanceDataForGPU>>(config.instanceDataEntity);
	assert(instanceDataIndex && "InstanceData entity does not have InstanceData component");
	auto subObjectDrawMeshDataIndex = registry_->GetComponent<Index<DrawMeshData>>(config.subObjectDrawMeshDataEntity);
	assert(subObjectDrawMeshDataIndex && "SubObject DrawMeshData entity does not have DrawMeshData component");
	auto subObjectInstanceDataIndex = registry_->GetComponent<Index<InstanceDataForGPU>>(config.subObjectInstanceDataEntity);
	assert(subObjectInstanceDataIndex && "SubObject InstanceData entity does not have InstanceData component");

	CullingObjectData cullingObjectData{
		.transform = config.transform,
		.cullingMeshData = { .meshType = MeshType::kBranch, .blendMode = BlendMode::kBlendModeNone, .meshIndex = drawMeshDataIndex->value },
		.instanceIndex = instanceDataIndex->value,
		.useCulling = 1,
		.hasSubObject = 1,
		.cullingSubObjectData = {
			.cullingMeshData = { .meshType = MeshType::kLeaf, .blendMode = BlendMode::kBlendModeNormal, .meshIndex = subObjectDrawMeshDataIndex->value },
			.instanceOffset = subObjectInstanceDataIndex->value,
			.instanceCount = config.instanceCount
		}
	};

	Entity entity = registry_->GenerateEntity();
	registry_->AddComponent(entity, EntityName{ .value = "Tree" + std::to_string(treeEntityCounter_++) });
	registry_->AddComponent(entity, gpuDataPools_->cullingObjectDataPool->Allocator(cullingObjectData));
	return entity;
}

void EntityManager::DestroyEntity(Entity entity) {
	if (auto transformIndex = registry_->GetComponent<Index<TransformData>>(entity)) {
		gpuDataPools_->transformDataPool->Free(*transformIndex);
	}

	if (auto materialIndex = registry_->GetComponent<Index<MaterialForGPU>>(entity)) {
		gpuDataPools_->materialPool->Free(*materialIndex);
	}

	if (auto leafInfoIndex = registry_->GetComponent<Index<LeafInfoForGPU>>(entity)) {
		gpuDataPools_->leafInfoPool->Free(*leafInfoIndex);
	}

	if (auto instanceDataIndex = registry_->GetComponent<Index<InstanceDataForGPU>>(entity)) {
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

	if (auto cullingObjectDataIndex = registry_->GetComponent<Index<CullingObjectData>>(entity)) {
		gpuDataPools_->cullingObjectDataPool->Free(*cullingObjectDataIndex);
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

	const Index<DrawMeshData> drawMeshDataIndex = gpuDataPools_->drawMeshDataPool->Allocator(system.MakeDrawMeshData(meshName));
	if (drawMeshDataIndex.value == std::numeric_limits<uint32_t>::max()) {
		gpuDataPools_->vertexDataForAABBPool->Free(vertexRange);
		return false;
	}
	
	const Index<MeshInfoForAABB> meshInfoForAABBIndex = gpuDataPools_->meshInfoForAABBPool->Allocator(system.MakeMeshInfoForAABB(vertexRange, drawMeshDataIndex.value));
	if (meshInfoForAABBIndex.value == std::numeric_limits<uint32_t>::max()) {
		gpuDataPools_->drawMeshDataPool->Free(drawMeshDataIndex);
		gpuDataPools_->vertexDataForAABBPool->Free(vertexRange);
		return false;
	}

	registry_->AddComponent(entity, meshInfoForAABBIndex);
	registry_->AddComponent(entity, drawMeshDataIndex);
	return true;
}