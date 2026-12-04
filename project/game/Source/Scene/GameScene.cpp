#include "GameScene.h"
#include "SampleScene.h"
#include "TestScene.h"
#include "EntityComponentSystem.h"
#include "SceneManager.h"
#include "Input.h"
#include "Skybox.h"
#include "SkyboxFactory.h"
#include "GroundFactory.h"
#include "Player.h"
#include "CameraController.h"
#include "Primitive.h"
#include "TreeSpeciesDatabase.h"
#include "TreeEntityManager.h"
#include "PoissonDiskSampler.h"
#include "DebugCamera.h"
#include "DirectionalLight.h"
#include "Logger.h"
#include "CPUTimer.h"

#ifdef USE_IMGUI
#include <imgui.h>
#endif // USE_IMGUI

GameScene::GameScene() = default;
GameScene::~GameScene() = default;

void GameScene::OnInitialize() {
	// マネージャーの取得
	SceneManager *sceneManager = GetSceneManager();
	Registry *registry = GetRegistry();
	InstanceAllocator *instanceAllocator = GetInstanceAllocator();
	FootprintManager *footprintManager = GetFootprintManager();
	TreeGenerator *treeGenerator = GetTreeGenerator();
	TreeEntityManager *treeEntityManager = GetTreeEntityManager();
	MeshManager *meshManager = sceneManager->GetMeshManager();
	TextureManager *textureManager = sceneManager->GetTextureManager();
	std::ofstream *logStream = sceneManager->GetLogStream();
	Input *input = sceneManager->GetInput();
	PoissonDiskSampler sampler;
	std::vector<Vector2> samples = sampler.Generate(kFieldWidth, kFieldHeight, kMinIntervalRadius);

	// ジェネレーターの初期化
	PrimitiveGenerator primitiveGenerator{ meshManager, textureManager };
	SkyboxGenerator skyboxGenerator{ meshManager, textureManager };

	// スカイボックスエンティティの作成
	SkyboxFactory::Create(*registry, skyboxGenerator);

	// 地面の作成
	GroundFactory::Create(*registry, primitiveGenerator, *instanceAllocator);

	// 森の作成
	uint32_t treeCount = 0;
	const uint32_t kTreeSpeciesCount = 7;
	const uint32_t kLeafPerBranch = 3;
	std::array<Primitive, kTreeSpeciesCount> treePrimitives;
	std::array<uint32_t, kTreeSpeciesCount> branchCounts;
	std::array<std::vector<LeafTransform>, kTreeSpeciesCount> leafTransforms;
	for (size_t i = 0; i < kTreeSpeciesCount; i++) {
		TreeConfig treeConfig = MakeTreeConfig(static_cast<TreeSpecies>(i));
		treeConfig.killRadius *= 1.5f;
		treePrimitives[i] = treeGenerator->Generate(treeConfig);
		branchCounts[i] = treeGenerator->GetBranchCount();
		for (uint32_t j = 0; j < branchCounts[i]; j++) {
			for (uint32_t k = 0; k < kLeafPerBranch; k++) {
				leafTransforms[i].emplace_back(treeGenerator->GetLeafTransform(j));
			}
		}
	}

	for (uint32_t i = 0; i < samples.size(); i++) {
		const Vector3 treePosition = { samples[i].x - kFieldWidth / 2.0f, 0.0f, samples[i].y - kFieldHeight / 2.0f };
		uint32_t treeEntity = treeEntityManager->CreateEntity(treePrimitives[i % kTreeSpeciesCount], treePosition);
		const Primitive leafPrimitive = primitiveGenerator.CreatePlane("LeafMesh" + std::to_string(treeCount++), "white8x8.png");
		for (uint32_t j = 0; j < branchCounts[i % kTreeSpeciesCount]; j++) {
			for (uint32_t k = 0; k < kLeafPerBranch; k++) {
				LeafTransform leafTransform = leafTransforms[i % kTreeSpeciesCount][j * kLeafPerBranch + k];
				treeEntityManager->CreateLeafEntity(treeEntity, leafPrimitive, treePosition + leafTransform.position, leafTransform.rotation, branchCounts[i % kTreeSpeciesCount] * kLeafPerBranch);
			}
		}
	}
	Logger::Log(*logStream, "TreeCount: " + std::to_string(treeCount) + "\n");

	// プレイヤーの初期化
	player_ = std::make_unique<Player>(registry, instanceAllocator, footprintManager);
	player_->Initialize();
	player_->SetCameraEntity(GetCameraEntity(CameraType::kMainCamera));

	// カメラコントローラーの初期化
	cameraController_ = std::make_unique<CameraController>(registry, input);
	cameraController_->Initialize(GetCameraEntity(CameraType::kMainCamera), player_->GetEntity());

	// 平行光源の設定
	auto directionalLight = registry->GetComponent<DirectionalLight>(GetDirectionalLightEntity());
	directionalLight->direction = { 0.5f, -1.0f, 0.2f };

	// 木の設定エンティティの追加
	uint32_t entity = registry->GenerateEntity();
	registry->AddComponent(entity, Name{ .value = "TreeConfig" });
	registry->AddComponent(entity, MakeTreeConfig(TreeSpecies::Willow));
}

void GameScene::OnUpdate(float deltaTime) {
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
		sceneManager->SetNextScene(std::make_unique<GameScene>());
	}

	// メインカメラの更新
	if (!IsDebugCameraActive()) {
		cameraController_->Update();
	}

	// プレイヤーの移動量のクリア
	player_->ClearMove();

	// プレイヤーの移動
	if (input->IsPressKey(DIK_W)) {
		player_->Move(0.0f, 1.0f);
	}

	if (input->IsPressKey(DIK_A)) {
		player_->Move(-1.0f, 0.0f);
	}

	if (input->IsPressKey(DIK_S)) {
		player_->Move(0.0f, -1.0f);
	}

	if (input->IsPressKey(DIK_D)) {
		player_->Move(1.0f, 0.0f);
	}

	// プレイヤーの更新
	player_->Update(deltaTime);
}