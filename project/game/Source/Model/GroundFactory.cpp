#include "GroundFactory.h"
#include "EntityComponentSystem.h"
#include "EntityName.h"
#include "World.h"
#include "GPUDataIndexPool.h"
#include "Primitive.h"
#include "Texture.h"
#include "Transform.h"
#include "Material.h"
#include "InstanceData.h"
#include "DrawMeshData.h"
#include "CullingObjectData.h"
#include "UVTransform.h"
#include "FootprintMap.h"

void GroundFactory::Create(Registry &registry, PrimitiveGenerator &primitiveGenerator, ModelManager &modelManager, TextureManager &textureManager, MeshManager &meshManager, GPUDataPools &gpuDataPools) {
	DrawMeshDataSystem system{ &registry, &modelManager, &meshManager };

	// 下レイヤーの地面のエンティティを生成
	uint32_t textureHandle = textureManager.GetTextureReadHandle("grass_ground_diff_1k.jpg");
	const UVTransform uvTransform{ .scale = { 16.0f, 16.0f } };
	MaterialForGPU material{ .textureHandle = textureHandle, .enableLighting = false, .uvTransformMatrix = MakeAffineMatrix(uvTransform.scale, uvTransform.rotate, uvTransform.translate) };
	const QuaternionTransform transform{ .scale = { 512.0f, 512.0f, 1.0f }, .rotate = Quaternion::MakeRotateAxisAngleQuaternion({ 1.0f, 0.0f, 0.0f }, std::numbers::pi_v<float> / 2.0f) };
	Primitive primitive = primitiveGenerator.CreatePlane("Ground", "grass_ground_diff_1k.jpg");
	auto vertices = system.MakeVertexDataForAABB(primitive.meshName);
	Range vertexRange = gpuDataPools.vertexDataForAABBPool->Allocator(vertices);
	const Index<TransformData> transformIndex = gpuDataPools.transformDataPool->Allocator(TransformSystem::QuaternionTransformToTransformData(transform, false));
	Index<MaterialForGPU> materialIndex = gpuDataPools.materialPool->Allocator(material);
	InstanceDataForGPU instanceData{ .transformIndex = transformIndex.value, .materialIndex = materialIndex.value };
	Index<InstanceDataForGPU> instanceDataIndex = gpuDataPools.instanceDataPool->Allocator(instanceData);
	Index<DrawMeshData> drawMeshDataIndex = gpuDataPools.drawMeshDataPool->Allocator(system.MakeDrawMeshData(primitive.meshName));
	Index<MeshInfoForAABB> meshInfoForAABBIndex = gpuDataPools.meshInfoForAABBPool->Allocator(system.MakeMeshInfoForAABB(vertexRange, drawMeshDataIndex.value));
	CullingObjectData cullingObjectData{
		.transform = transform,
		.cullingMeshData = { .meshType = MeshType::kPlane, .blendMode = BlendMode::kBlendModeNone, .meshIndex = drawMeshDataIndex.value },
		.instanceIndex = instanceDataIndex.value,
		.useCulling = 1,
	};
	Index<CullingObjectData> cullingObjectDataIndex = gpuDataPools.cullingObjectDataPool->Allocator(cullingObjectData);
	Entity entity = registry.GenerateEntity();

	// 上レイヤーの地面のエンティティを生成
	textureHandle = textureManager.GetTextureReadHandle("FootprintMap");
	material = MaterialForGPU{ .textureHandle = textureHandle, .enableLighting = false };
	primitive = primitiveGenerator.CreatePlane("FootprintMap", "FootprintMap");
	vertices = system.MakeVertexDataForAABB(primitive.meshName);
	vertexRange = gpuDataPools.vertexDataForAABBPool->Allocator(vertices);
	materialIndex = gpuDataPools.materialPool->Allocator(material);
	instanceData = InstanceDataForGPU{ .transformIndex = transformIndex.value, .materialIndex = materialIndex.value };
	instanceDataIndex = gpuDataPools.instanceDataPool->Allocator(instanceData);
	drawMeshDataIndex = gpuDataPools.drawMeshDataPool->Allocator(system.MakeDrawMeshData(primitive.meshName));
	meshInfoForAABBIndex = gpuDataPools.meshInfoForAABBPool->Allocator(system.MakeMeshInfoForAABB(vertexRange, drawMeshDataIndex.value));
	cullingObjectData = CullingObjectData{
		.transform = transform,
		.cullingMeshData = { .meshType = MeshType::kPlane, .blendMode = BlendMode::kBlendModeAdditive, .meshIndex = drawMeshDataIndex.value },
		.instanceIndex = instanceDataIndex.value,
		.useCulling = 1,
	};
	cullingObjectDataIndex = gpuDataPools.cullingObjectDataPool->Allocator(cullingObjectData);
	entity = registry.GenerateEntity();
	registry.AddComponent(entity, primitive);
	registry.AddComponent(entity, FootprintMap{ .terrainOriginXZ = { -512.0f, -512.0f }, .terrainSizeXZ = { 1024.0f, 1024.0f } });
}