#include "GroundFactory.h"
#include "EntityComponentSystem.h"
#include "World.h"
#include "GPUDataPool.h"
#include "Primitive.h"
#include "Texture.h"
#include "Transform.h"
#include "Material.h"
#include "InstanceData.h"
#include "UVTransform.h"
#include "FootprintMap.h"

void GroundFactory::Create(Registry &registry, PrimitiveGenerator &primitiveGenerator, const TextureManager &textureManager, GPUDataPools &gpuDataPools) {
	// 下レイヤーの地面のエンティティを生成
	uint32_t textureHandle = textureManager.GetTextureReadHandle("grass_ground_diff_1k.jpg");
	Material material{ .textureHandle = textureHandle, .enableLighting = false };
	QuaternionTransform transform{ .scale = { 512.0f, 512.0f, 1.0f }, .rotate = Quaternion::MakeRotateAxisAngleQuaternion({ 1.0f, 0.0f, 0.0f }, std::numbers::pi_v<float> / 2.0f) };
	Index<TransformData> transformIndex = gpuDataPools.transformDataPool->Allocator(TransformSystem::QuaternionTransformToTransformData(transform, false));
	Index<Material> materialIndex = gpuDataPools.materialPool->Allocator(material);
	InstanceData instanceData{ .transformIndex = transformIndex.value, .materialIndex = materialIndex.value };
	uint32_t entity = registry.GenerateEntity();
	registry.AddComponent(entity, Name{ .value = "Ground" });
	registry.AddComponent(entity, MeshType::kPlane);
	registry.AddComponent(entity, BlendMode::kBlendModeNone);
	registry.AddComponent(entity, transform);
	registry.AddComponent(entity, material);
	registry.AddComponent(entity, instanceData);
	registry.AddComponent(entity, UVTransform{ .scale = { 8.0f, 8.0f } });
	registry.AddComponent(entity, DirtyMaterial{});
	registry.AddComponent(entity, DirtyIndirectCommandData{});
	registry.AddComponent(entity, transformIndex);
	registry.AddComponent(entity, materialIndex);
	registry.AddComponent(entity, gpuDataPools.instanceDataPool->Allocator(instanceData));
	registry.AddComponent(entity, primitiveGenerator.CreatePlane("Ground", "grass_ground_diff_1k.jpg"));

	// 上レイヤーの地面のエンティティを生成
	textureHandle = textureManager.GetTextureReadHandle("footprintMap.png");
	material = Material{ .textureHandle = textureHandle, .enableLighting = false };
	materialIndex = gpuDataPools.materialPool->Allocator(material);
	instanceData = InstanceData{ .transformIndex = transformIndex.value, .materialIndex = materialIndex.value };
	entity = registry.GenerateEntity();
	registry.AddComponent(entity, Name{ .value = "FootprintMap" });
	registry.AddComponent(entity, MeshType::kPlane);
	registry.AddComponent(entity, BlendMode::kBlendModeAdditive);
	registry.AddComponent(entity, transform);
	registry.AddComponent(entity, material);
	registry.AddComponent(entity, instanceData);
	registry.AddComponent(entity, DirtyIndirectCommandData{});
	registry.AddComponent(entity, transformIndex);
	registry.AddComponent(entity, materialIndex);
	registry.AddComponent(entity, gpuDataPools.instanceDataPool->Allocator(instanceData));
	registry.AddComponent(entity, primitiveGenerator.CreatePlane("FootprintMap", "footprintMap.png"));
	registry.AddComponent(entity, FootprintMap{ .terrainOriginXZ = { -512.0f, -512.0f }, .terrainSizeXZ = { 1024.0f, 1024.0f } });
}