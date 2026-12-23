#include "SkyboxFactory.h"
#include "EntityComponentSystem.h"
#include "EntityName.h"
#include "Skybox.h"
#include "Transform.h"

void SkyboxFactory::Create(Registry &registry, SkyboxGenerator &skyboxGenerator) {
	// スカイボックスエンティティを生成
	Entity entity = registry.GenerateEntity();
	registry.AddComponent(entity, EntityName{ .value = "Skybox" });
	registry.AddComponent(entity, DirtyTransform{});
	registry.AddComponent(entity, skyboxGenerator.CreateSkybox("Skybox", "kloofendal_48d_partly_cloudy_puresky_2k.dds"));
	registry.AddComponent(entity, EulerTransform{ .scale = { 512.0f, 512.0f, 512.0f } });
	registry.AddComponent(entity, CommonTransform{});
}