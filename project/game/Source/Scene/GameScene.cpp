#include "GameScene.h"
#include "SampleScene.h"
#include "TestScene.h"
#include "EntityComponentSystem.h"
#include "EntityName.h"
#include "SceneManager.h"
#include "GPUDataIndexPool.h"
#include "Input.h"
#include "Skybox.h"
#include "SkyboxFactory.h"
#include "GroundFactory.h"
#include "Player.h"
#include "CameraController.h"
#include "Primitive.h"
#include "Transform.h"
#include "Material.h"
#include "LeafInfo.h"
#include "InstanceData.h"
#include "Texture.h"
#include "TreeSpeciesDatabase.h"
#include "EntityManager.h"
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
	FootprintManager *footprintManager = GetFootprintManager();
	TreeGenerator *treeGenerator = GetTreeGenerator();
	EntityManager *entityManager = GetEntityManager();
	GPUDataPools *gpuDataPools = sceneManager->GetGPUDataPools();
	MeshManager *meshManager = sceneManager->GetMeshManager();
	TextureManager *textureManager = sceneManager->GetTextureManager();
	ModelManager *modelManager = sceneManager->GetModelManager();
	std::ofstream *logStream = sceneManager->GetLogStream();
	Input *input = sceneManager->GetInput();
	PoissonDiskSampler sampler;
	std::vector<Vector2> samples = sampler.Generate(kFieldWidth, kFieldHeight, kMinIntervalRadius);

	// ジェネレーターの初期化
	PrimitiveGenerator primitiveGenerator{ meshManager };
	SkyboxGenerator skyboxGenerator{ meshManager, textureManager };

	// スカイボックスエンティティの作成
	SkyboxFactory::Create(*registry, skyboxGenerator);

	// 地面の作成
	GroundFactory::Create(*registry, primitiveGenerator, *modelManager, *textureManager, *meshManager, *gpuDataPools);

	// 木の設定エンティティの追加
	LeafInfoForCPU editLeafInfo = MakeLeafInfo(TreeSpecies::Willow);
	Entity entity = registry->GenerateEntity();
	registry->AddComponent(entity, EntityName{ .value = "EditTree" });
	registry->AddComponent(entity, MakeTreeConfig(TreeSpecies::Willow));
	registry->AddComponent(entity, editLeafInfo);
	registry->AddComponent(entity, gpuDataPools->leafInfoPool->Allocator(LeafInfoSystem::LeafInfoForCPUToLeafInfoForGPU(editLeafInfo)));

	// 森の作成
	uint32_t treeCount = 0;
	const uint32_t kTreeSpeciesCount = 7;
	const uint32_t kLeafPerBranch = 3;
	std::array<uint32_t, kTreeSpeciesCount> branchCounts;
	std::array<std::vector<QuaternionTransform>, kTreeSpeciesCount> leafTransforms;
	std::array<Entity, kTreeSpeciesCount> branchPrimitiveEntities;
	std::array<Entity, kTreeSpeciesCount> leafInfoEntities;
	for (size_t i = 0; i < kTreeSpeciesCount; i++) {
		TreeConfig treeConfig = MakeTreeConfig(static_cast<TreeSpecies>(i));
		const Primitive branchPrimitive = treeGenerator->Generate(treeConfig);
		branchPrimitiveEntities[i] = entityManager->CreatePrimitiveEntity(branchPrimitive);
		branchCounts[i] = treeGenerator->GetBranchCount();
		LeafInfoForCPU leafInfo = MakeLeafInfo(static_cast<TreeSpecies>(i));
		leafInfoEntities[i] = entityManager->CreateLeafInfoEntity(leafInfo);
		for (uint32_t j = 0; j < branchCounts[i]; j++) {
			if (!treeGenerator->IsTrunk(j)) {
				for (uint32_t k = 0; k < kLeafPerBranch; k++) {
					leafTransforms[i].emplace_back(treeGenerator->GetLeafTransform(j));
				}
			}
		}
		Logger::Log(*logStream, "LeafCount: " + std::to_string(leafTransforms[i].size()) + "\n");
	}

	uint32_t textureHandle = textureManager->GetTextureReadHandle("Bark001_1K-JPG_Color.jpg");
	MaterialForCPU material{ .textureHandle = textureHandle, .environmentCoefficient = 0.0f };
	Entity branchMaterialEntity = entityManager->CreateMaterialEntity(material);
	textureHandle = textureManager->GetTextureReadHandle("white8x8.png");
	material.textureHandle = textureHandle;
	Entity whiteMaterialEntity = entityManager->CreateMaterialEntity(material);
	for (uint32_t i = 0; i < samples.size(); i++) {
		const Vector3 treePosition = { samples[i].x - kFieldWidth / 2.0f, 0.0f, samples[i].y - kFieldHeight / 2.0f };
		const Primitive leafPrimitive = primitiveGenerator.CreatePlane("LeafMesh" + std::to_string(treeCount++), "white8x8.png");
		Entity leafPrimitiveEntity = entityManager->CreatePrimitiveEntity(leafPrimitive);
		Entity leafOffsetEntity = std::numeric_limits<Entity>::max();
		for (QuaternionTransform &leafTransform : leafTransforms[i % kTreeSpeciesCount]) {
			QuaternionTransform transformedLeafTransform = leafTransform;
			transformedLeafTransform.translate += treePosition;
			Entity transformEntity = entityManager->CreateQuaternionTransformEntity(transformedLeafTransform);
			InstanceDataForCPU instanceData{ .transformEntity = transformEntity, .materialEntity = whiteMaterialEntity, .leafInfoEntity = leafInfoEntities[i % kTreeSpeciesCount] };
			Entity instanceDataEntity = entityManager->CreateInstanceDataEntity(instanceData);
			if (leafOffsetEntity == std::numeric_limits<Entity>::max()) {
				leafOffsetEntity = instanceDataEntity;
			}
		}
		QuaternionTransform treeTransform{ .translate = treePosition };
		Entity treeTransformEntity = entityManager->CreateQuaternionTransformEntity(treeTransform);
		InstanceDataForCPU treeInstanceData{ .transformEntity = treeTransformEntity, .materialEntity = branchMaterialEntity };
		Entity treeInstanceDataEntity = entityManager->CreateInstanceDataEntity(treeInstanceData);
		CullingObjectDataConfig config{
			.transform = treeTransform,
			.drawMeshDataEntity = branchPrimitiveEntities[i % kTreeSpeciesCount],
			.instanceDataEntity = treeInstanceDataEntity,
			.subObjectDrawMeshDataEntity = leafPrimitiveEntity,
			.subObjectInstanceDataEntity = leafOffsetEntity,
			.instanceCount = static_cast<uint32_t>(leafTransforms[i % kTreeSpeciesCount].size())
		};
		Entity treeEntity = entityManager->CreateTreeEntity(config);
	}
	Logger::Log(*logStream, "TreeCount: " + std::to_string(treeCount) + "\n");

	// プレイヤーの初期化
	player_ = std::make_unique<Player>(registry, modelManager, meshManager, footprintManager, gpuDataPools);
	player_->Initialize(whiteMaterialEntity);
	player_->SetCameraEntity(GetCameraEntity(CameraType::kMainCamera));

	// カメラコントローラーの初期化
	cameraController_ = std::make_unique<CameraController>(registry, input);
	cameraController_->Initialize(GetCameraEntity(CameraType::kMainCamera), player_->GetEntity());

	// 平行光源の設定
	auto directionalLight = registry->GetComponent<DirectionalLight>(GetDirectionalLightEntity());
	directionalLight->direction = { 0.5f, -1.0f, 0.2f };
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
