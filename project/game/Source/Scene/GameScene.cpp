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
#include "DrawMeshData.h"
#include "CullingObjectData.h"
#include "Texture.h"
#include "TreeSpeciesDatabase.h"
#include "EntityManager.h"
#include "PoissonDiskSampler.h"
#include "DebugCamera.h"
#include "Camera.h"
#include "DirectionalLight.h"
#include "Logger.h"
#include <magic_enum/magic_enum.hpp>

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
	LeafInfoForCPU editLeafInfo = GetLeafInfo(TreeSpecies::Willow);
	Entity entity = registry->GenerateEntity();
	registry->AddComponent(entity, EntityName{ .value = "EditTree" });
	registry->AddComponent(entity, GetTreeConfig(TreeSpecies::Willow));
	registry->AddComponent(entity, editLeafInfo);
	registry->AddComponent(entity, gpuDataPools->leafInfoPool->Allocator(LeafInfoSystem::LeafInfoForCPUToLeafInfoForGPU(editLeafInfo)));

	// 森の作成
	constexpr size_t kTreeSpeciesCount = magic_enum::enum_count<TreeSpecies>();
	std::array<Index<DrawMeshData>, kTreeSpeciesCount> branchPrimitiveIndices;
	std::array<Index<LeafInfoForGPU>, kTreeSpeciesCount> leafInfoIndices;
	std::array<std::vector<Index<TransformData>>, kTreeSpeciesCount> leafTransformIndices;
	DrawMeshDataSystem drawMeshDataSystem{ registry, modelManager, meshManager };
	for (size_t i = 0; i < kTreeSpeciesCount; i++) {
		TreeConfig treeConfig = GetTreeConfig(static_cast<TreeSpecies>(i));
		const Primitive branchPrimitive = treeGenerator->Generate(treeConfig);
		const auto vertices = drawMeshDataSystem.MakeVertexDataForAABB(branchPrimitive.meshName);
		const Range vertexRange = gpuDataPools->vertexDataForAABBPool->Allocator(vertices);
		const Index<DrawMeshData> drawMeshDataIndex = gpuDataPools->drawMeshDataPool->Allocator(drawMeshDataSystem.MakeDrawMeshData(branchPrimitive.meshName));
		const Index<MeshInfoForAABB> meshInfoForAABBIndex = gpuDataPools->meshInfoForAABBPool->Allocator(drawMeshDataSystem.MakeMeshInfoForAABB(vertexRange, drawMeshDataIndex.value));
		branchPrimitiveIndices[i] = drawMeshDataIndex;
		LeafInfoForCPU leafInfo = GetLeafInfo(static_cast<TreeSpecies>(i));
		leafInfoIndices[i] = gpuDataPools->leafInfoPool->Allocator(LeafInfoSystem::LeafInfoForCPUToLeafInfoForGPU(leafInfo));
		for (uint32_t j = 0; j < treeGenerator->GetBranchCount(); j++) {
			for (uint32_t k = 0; k < treeGenerator->GetLeafCount(j, treeConfig); k++) {
				TransformData transformData = TransformSystem::QuaternionTransformToTransformData(treeGenerator->GetLeafTransform(j), false);
				Index<TransformData> transformIndex = gpuDataPools->transformDataPool->Allocator(transformData);
				leafTransformIndices[i].emplace_back(transformIndex);
			}
		}
		Logger::Log(*logStream, "LeafCount: " + std::to_string(leafTransformIndices[i].size()) + "\n");
	}

	uint32_t textureHandle = textureManager->GetTextureReadHandle("Bark001_1K-JPG_Color.jpg");
	MaterialForCPU material{ .textureHandle = textureHandle, .environmentCoefficient = 0.0f };
	Index<MaterialForGPU> branchMaterialIndex = gpuDataPools->materialPool->Allocator(MaterialSystem::MaterialForCPUToMaterialForGPU(material));
	textureHandle = textureManager->GetTextureReadHandle("white8x8.png");
	material.textureHandle = textureHandle;
	Index<MaterialForGPU> whiteMaterialIndex = gpuDataPools->materialPool->Allocator(MaterialSystem::MaterialForCPUToMaterialForGPU(material));
	uint32_t treeCount = 0;
	for (uint32_t i = 0; i < samples.size(); i++) {
		const Primitive leafPrimitive = primitiveGenerator.CreatePlane("LeafMesh" + std::to_string(treeCount++), "white8x8.png");
		const auto vertices = drawMeshDataSystem.MakeVertexDataForAABB(leafPrimitive.meshName);
		const Range vertexRange = gpuDataPools->vertexDataForAABBPool->Allocator(vertices);
		const Index<DrawMeshData> drawMeshDataIndex = gpuDataPools->drawMeshDataPool->Allocator(drawMeshDataSystem.MakeDrawMeshData(leafPrimitive.meshName));
		const Index<MeshInfoForAABB> meshInfoForAABBIndex = gpuDataPools->meshInfoForAABBPool->Allocator(drawMeshDataSystem.MakeMeshInfoForAABB(vertexRange, drawMeshDataIndex.value));
		QuaternionTransform treeTransform{ .translate = { samples[i].x - kFieldWidth / 2.0f, 0.0f, samples[i].y - kFieldHeight / 2.0f } };
		TransformData treeTransformData = TransformSystem::QuaternionTransformToTransformData(treeTransform, false);
		Index<TransformData> treeTransformIndex = gpuDataPools->transformDataPool->Allocator(treeTransformData);
		uint32_t leafOffsetIndex = std::numeric_limits<uint32_t>::max();
		for (const Index<TransformData> leafTransformIndex : leafTransformIndices[i % kTreeSpeciesCount]) {
			InstanceDataForGPU instanceDataForGPU = {
				.transformIndex = leafTransformIndex.value,
				.parentTransformIndex = treeTransformIndex.value,
				.materialIndex = whiteMaterialIndex.value,
				.leafInfoIndex = leafInfoIndices[i % kTreeSpeciesCount].value
			};
			Index<InstanceDataForGPU> instanceDataIndex = gpuDataPools->instanceDataPool->Allocator(instanceDataForGPU);
			if (leafOffsetIndex == std::numeric_limits<uint32_t>::max()) {
				leafOffsetIndex = instanceDataIndex.value;
			}
		}
		InstanceDataForGPU treeInstanceDataForGPU = {
			.transformIndex = treeTransformIndex.value,
			.materialIndex = branchMaterialIndex.value,
		};
		Index<InstanceDataForGPU> treeInstanceDataIndex = gpuDataPools->instanceDataPool->Allocator(treeInstanceDataForGPU);
		CullingObjectData cullingObjectData{
			.transform = treeTransform,
			.cullingMeshData = { .meshType = MeshType::kBranch, .blendMode = BlendMode::kBlendModeNone, .meshIndex = branchPrimitiveIndices[i % kTreeSpeciesCount].value},
			.instanceIndex = treeInstanceDataIndex.value,
			.useCulling = 1,
			.hasSubObject = 1,
			.cullingSubObjectData = {
				.cullingMeshData = { .meshType = MeshType::kLeaf, .blendMode = BlendMode::kBlendModeNormal, .meshIndex = drawMeshDataIndex.value },
				.instanceOffset = leafOffsetIndex,
				.instanceCount = static_cast<uint32_t>(leafTransformIndices[i % kTreeSpeciesCount].size())
			}
		};
		Index<CullingObjectData> cullingObjectDataIndex = gpuDataPools->cullingObjectDataPool->Allocator(cullingObjectData);
	}
	Logger::Log(*logStream, "TreeCount: " + std::to_string(treeCount) + "\n");

	// カメラと平行光源のエンティティの取得
	Entity cameraEntity = GetCameraEntity(CameraType::kMainCamera);
	Entity directionalLightEntity = GetDirectionalLightEntity();

	// プレイヤーの初期化
	player_ = std::make_unique<Player>(registry, modelManager, meshManager, footprintManager, gpuDataPools);
	player_->Initialize(whiteMaterialIndex);
	player_->SetCameraEntity(cameraEntity);

	// カメラコントローラーの初期化
	cameraController_ = std::make_unique<CameraController>(registry, input);
	cameraController_->Initialize(cameraEntity, player_->GetEntity());

	// カメラの設定
	auto camera = registry->GetComponent<Camera>(cameraEntity);
	camera->farZ = 256.0f;

	// 平行光源の設定
	auto directionalLight = registry->GetComponent<DirectionalLight>(directionalLightEntity);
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