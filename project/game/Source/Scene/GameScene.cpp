#define NOMINMAX
#include "GameScene.h"
#include "TestScene.h"
#include "SampleScene.h"
#include "SceneManager.h"
#include "Input.h"
#include "EntityComponentSystem.h"
#include "Skybox.h"
#include "SkyboxFactory.h"
#include "GroundFactory.h"
#include "Player.h"
#include "CameraController.h"
#include "Primitive.h"
#include "TreeSpeciesDatabase.h"
#include "TreeEntityManager.h"
#include "PoissonDiskSampler.h"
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
	GroundFactory::Create(*registry, *instanceAllocator);

	// 森の作成
	CPUTimer treeTimer;
	treeTimer.Begin();
	TreeConfig treeConfig = MakeTreeConfig(TreeSpecies::Cedar);
	treeConfig.killRadius *= 1.5f;
	treeGenerator->GenerateLeaves(treeConfig);
	const Primitive treePrimitive = treeGenerator->Generate(treeConfig);
	treeTimer.End();
	Logger::Log(*logStream, "Tree generation time: " + std::to_string(treeTimer.GetMs()) + " ms\n");

	for (const Vector2 &sample : samples) {
		const Vector3 treePosition = { sample.x - kFieldWidth / 2.0f, 0.0f, sample.y - kFieldHeight / 2.0f };
		treeEntityManager->CreateEntity(treePrimitive, treePosition);
	}
	Logger::Log(*logStream, "TreeCount: " + std::to_string(samples.size()) + "\n");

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