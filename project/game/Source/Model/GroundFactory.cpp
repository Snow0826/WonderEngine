#include "GroundFactory.h"
#include "EntityComponentSystem.h"
#include "World.h"
#include "InstanceAllocator.h"
#include "Primitive.h"
#include "Transform.h"
#include "Material.h"
#include "UVTransform.h"
#include "FootprintMap.h"

void GroundFactory::Create(Registry &registry, PrimitiveGenerator &primitiveGenerator, InstanceAllocator &instanceAllocator) {
	// 下レイヤーの地面のエンティティを生成
	uint32_t entity = registry.GenerateEntity();
	registry.AddComponent(entity, Name{ .value = "Ground" });
	registry.AddComponent(entity, MeshType::kModel);
	registry.AddComponent(entity, BlendMode::kBlendModeNone);
	registry.AddComponent(entity, QuaternionTransform{ .scale = { 512.0f, 512.0f, 1.0f }, .rotate = Quaternion::MakeRotateAxisAngleQuaternion({ 1.0f, 0.0f, 0.0f }, std::numbers::pi_v<float> / 2.0f) });
	registry.AddComponent(entity, Material{ .enableLighting = false });
	registry.AddComponent(entity, UVTransform{ .scale = { 8.0f, 8.0f } });
	registry.AddComponent(entity, DirtyTransform{});
	registry.AddComponent(entity, DirtyRelationshipTransform{});
	registry.AddComponent(entity, DirtyMaterial{});
	registry.AddComponent(entity, DirtyTextureData{});
	registry.AddComponent(entity, DirtyIndirectCommandData{});
	registry.AddComponent(entity, instanceAllocator.Allocate(entity));
	registry.AddComponent(entity, primitiveGenerator.CreatePlane("Ground", "grass_ground_diff_1k.jpg"));

	// 上レイヤーの地面のエンティティを生成
	entity = registry.GenerateEntity();
	registry.AddComponent(entity, Name{ .value = "FootprintMap" });
	registry.AddComponent(entity, MeshType::kModel);
	registry.AddComponent(entity, BlendMode::kBlendModeAdditive);
	registry.AddComponent(entity, QuaternionTransform{ .scale = { 512.0f, 512.0f, 1.0f }, .rotate = Quaternion::MakeRotateAxisAngleQuaternion({ 1.0f, 0.0f, 0.0f }, std::numbers::pi_v<float> / 2.0f) });
	registry.AddComponent(entity, Material{ .enableLighting = false });
	registry.AddComponent(entity, DirtyTransform{});
	registry.AddComponent(entity, DirtyRelationshipTransform{});
	registry.AddComponent(entity, DirtyMaterial{});
	registry.AddComponent(entity, DirtyTextureData{});
	registry.AddComponent(entity, DirtyIndirectCommandData{});
	registry.AddComponent(entity, instanceAllocator.Allocate(entity));
	registry.AddComponent(entity, primitiveGenerator.CreatePlane("FootprintMap", "footprintMap.png"));
	registry.AddComponent(entity, FootprintMap{ .terrainOriginXZ = { -512.0f, -512.0f }, .terrainSizeXZ = { 1024.0f, 1024.0f } });
}