#include "TestScene.h"
#include "SampleScene.h"
#include "GameScene.h"
#include "EntityComponentSystem.h"
#include "EntityName.h"
#include "SceneManager.h"
#include "GPUDataIndexPool.h"
#include "Input.h"
#include "Skybox.h"
#include "SkyboxFactory.h"
#include "GroundFactory.h"
#include "Primitive.h"
#include "Material.h"
#include "LeafInfo.h"
#include "Texture.h"
#include "TreeSpeciesDatabase.h"
#include "EntityManager.h"
#include "DebugCamera.h"
#include "DirectionalLight.h"

#ifdef USE_IMGUI
#include <imgui.h>
#endif // USE_IMGUI

TestScene::TestScene() = default;
TestScene::~TestScene() = default;

void TestScene::OnInitialize() {
	// マネージャーの取得
	SceneManager *sceneManager = GetSceneManager();
	Registry *registry = GetRegistry();
	TreeGenerator *treeGenerator = GetTreeGenerator();
	EntityManager *entityManager = GetEntityManager();
	Input *input = sceneManager->GetInput();
	GPUDataPools *gpuDataPools = sceneManager->GetGPUDataPools();
	MeshManager *meshManager = sceneManager->GetMeshManager();
	TextureManager *textureManager = sceneManager->GetTextureManager();

	// ジェネレーターの初期化
	PrimitiveGenerator primitiveGenerator{ meshManager };
	SkyboxGenerator skyboxGenerator{ meshManager, textureManager };

	// スカイボックスエンティティの作成
	SkyboxFactory::Create(*registry, skyboxGenerator);

	// 地面の作成
	GroundFactory::Create(*registry, primitiveGenerator, *textureManager, *gpuDataPools);

	// 木の設定エンティティの追加
	LeafInfo editLeafInfo = MakeLeafInfo(TreeSpecies::Willow);
	Entity entity = registry->GenerateEntity();
	registry->AddComponent(entity, EntityName{ .value = "EditTree" });
	registry->AddComponent(entity, MakeTreeConfig(TreeSpecies::Willow));
	registry->AddComponent(entity, editLeafInfo);
	registry->AddComponent(entity, gpuDataPools->leafInfoPool->Allocator(editLeafInfo));

	// 森の作成
	const uint32_t kLeafPerBranch = 3;
	TreeConfig treeConfig = MakeTreeConfig(TreeSpecies::Pine);
	LeafInfo leafInfo = MakeLeafInfo(TreeSpecies::Pine);
	uint32_t textureHandle = textureManager->GetTextureReadHandle("Bark001_1K-JPG_Color.jpg");
	Material material{ .textureHandle = textureHandle, .environmentCoefficient = 0.0f };
	Entity branchMaterialEntity = entityManager->CreateMaterialEntity(material);
	textureHandle = textureManager->GetTextureReadHandle("white8x8.png");
	material.textureHandle = textureHandle;
	Entity whiteMaterialEntity = entityManager->CreateMaterialEntity(material);
	Entity leafInfoEntity = entityManager->CreateLeafInfoEntity(leafInfo);
	const Primitive branchPrimitive = treeGenerator->Generate(treeConfig);
	const Primitive leafPrimitive = primitiveGenerator.CreatePlane("LeafMesh", "white8x8.png");
	Entity branchEntity = entityManager->CreateBranchEntity(branchPrimitive, branchMaterialEntity);
	uint32_t branchCount = treeGenerator->GetBranchCount();
	for (uint32_t i = 0; i < branchCount; i++) {
		if (!treeGenerator->IsTrunk(i)) {
			for (uint32_t j = 0; j < kLeafPerBranch; j++) {
				LeafTransform leafTransform = treeGenerator->GetLeafTransform(i);
				entityManager->CreateLeafEntity(leafPrimitive, whiteMaterialEntity, leafInfoEntity, leafTransform.position, leafTransform.rotation, branchEntity, branchCount * kLeafPerBranch);
			}
		}
	}

	// デバッグカメラの初期化
	debugCamera_ = std::make_unique<DebugCamera>(registry, input);
	debugCamera_->Initialize(GetCameraEntity(CameraType::kMainCamera));

	// 平行光源の設定
	auto directionalLight = registry->GetComponent<DirectionalLight>(GetDirectionalLightEntity());
	directionalLight->direction = { 0.5f, -1.0f, 0.2f };
}

void TestScene::OnUpdate(float deltaTime) {
	SceneManager *sceneManager = GetSceneManager();
	Input *input = sceneManager->GetInput();

	// テストシーンへの切り替え
	if (input->IsPressKey(DIK_1)) {
		sceneManager->SetNextScene(std::make_unique<TestScene>());
	}

	// サンプルシーンへの切り替え
	if (input->IsPressKey(DIK_2)) {
		sceneManager->SetNextScene(std::make_unique<SampleScene>());
	}

	// ゲームシーンへの切り替え
	if (input->IsPressKey(DIK_3)) {
		sceneManager->SetNextScene(std::make_unique<TestScene>());
	}

	// メインカメラの更新
	if (!IsDebugCameraActive()) {
		debugCamera_->Update();
	}
}
