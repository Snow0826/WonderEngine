#include "TestScene.h"
#include "SampleScene.h"
#include "GameScene.h"
#include "EntityComponentSystem.h"
#include "SceneManager.h"
#include "Input.h"
#include "Skybox.h"
#include "SkyboxFactory.h"
#include "GroundFactory.h"
#include "Primitive.h"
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

	// 森の作成
	const uint32_t kLeafPerBranch = 3;
	TreeConfig treeConfig = MakeTreeConfig(TreeSpecies::Pine);
	Primitive treePrimitive = treeGenerator->Generate(treeConfig);
	uint32_t textureHandle = textureManager->GetTextureReadHandle("Bark001_1K-JPG_Color.jpg");
	uint32_t branchMaterialEntity = entityManager->CreateMaterialEntity(textureHandle);
	textureHandle = textureManager->GetTextureReadHandle("white8x8.png");
	uint32_t whiteMaterialEntity = entityManager->CreateMaterialEntity(textureHandle);
	uint32_t branchEntity = entityManager->CreateBranchEntity(treePrimitive, branchMaterialEntity);
	const Primitive leafPrimitive = primitiveGenerator.CreatePlane("LeafMesh", "white8x8.png");
	uint32_t branchCount = treeGenerator->GetBranchCount();
	for (uint32_t i = 0; i < branchCount; i++) {
		if (!treeGenerator->IsTrunk(i)) {
			for (uint32_t j = 0; j < kLeafPerBranch; j++) {
				LeafTransform leafTransform = treeGenerator->GetLeafTransform(i);
				entityManager->CreateLeafEntity(leafPrimitive, whiteMaterialEntity, leafTransform.position, leafTransform.rotation, branchEntity, branchCount * kLeafPerBranch);
			}
		}
	}

	// デバッグカメラの初期化
	debugCamera_ = std::make_unique<DebugCamera>(registry, input);
	debugCamera_->Initialize(GetCameraEntity(CameraType::kMainCamera));

	// 平行光源の設定
	auto directionalLight = registry->GetComponent<DirectionalLight>(GetDirectionalLightEntity());
	directionalLight->direction = { 0.5f, -1.0f, 0.2f };

	// 木の設定エンティティの追加
	uint32_t entity = registry->GenerateEntity();
	registry->AddComponent(entity, Name{ .value = "TreeConfig" });
	registry->AddComponent(entity, MakeTreeConfig(TreeSpecies::Willow));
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