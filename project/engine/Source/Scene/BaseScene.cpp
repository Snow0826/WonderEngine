#include "BaseScene.h"
#include "SceneManager.h"
#include "Input.h"
#include "ComponentInspectorRegistry.h"
#include "HierarchyWindow.h"
#include "InspectorWindow.h"
#include "SceneViewWindow.h"
#include "GameViewWindow.h"
#include "SelectionContext.h"
#include "Window.h"
#include "Device.h"
#include "Renderer.h"
#include "World.h"
#include "Resource.h"
#include "GPUDataIndexPool.h"
#include "DebugRenderer.h"
#include "Texture.h"
#include "SkinCluster.h"
#include "EntityName.h"
#include "Primitive.h"
#include "Material.h"
#include "UVTransform.h"
#include "LeafInfo.h"
#include "InstanceData.h"
#include "DrawMeshData.h"
#include "CullingObjectData.h"
#include "Model.h"
#include "Particle.h"
#include "Sprite.h"
#include "Camera.h"
#include "DirectionalLight.h"
#include "PointLight.h"
#include "SpotLight.h"
#include "RigidBody.h"
#include "SoftBody.h"
#include "TreeGenerator.h"
#include "EntityManager.h"
#include "Footprint.h"
#include "CollisionSystem.h"
#include "AABBRenderer.h"
#include "SphereRenderer.h"
#include "PlaneRenderer.h"
#include "OBBRenderer.h"
#include "CapsuleRenderer.h"
#include "FrustumRenderer.h"
#include "SkeletonRenderer.h"
#include "Text.h"
#include "BitmapFont.h"
#include "Fade.h"
#include "Grid.h"
#include "DebugCamera.h"

#ifdef USE_IMGUI
#include <imgui.h>
#endif // USE_IMGUI

BaseScene::BaseScene() = default;
BaseScene::~BaseScene() = default;

void BaseScene::Initialize(SceneManager *sceneManager) {
	assert(sceneManager);
	sceneManager_ = sceneManager;
	Device *device = sceneManager_->GetDevice();
	Input *input = sceneManager_->GetInput();
	Renderer *renderer = sceneManager_->GetRenderer();
	std::ofstream *logStream = sceneManager_->GetLogStream();
	World *world = sceneManager_->GetWorld();
	GPUDataPools *gpuDataPools = sceneManager_->GetGPUDataPools();
	MeshManager *meshManager = sceneManager_->GetMeshManager();
	TextureManager *textureManager = sceneManager_->GetTextureManager();
	SkinClusterManager *skinClusterManager = sceneManager_->GetSkinClusterManager();
	ModelManager *modelManager = sceneManager_->GetModelManager();
	ParticleManager *particleManager = sceneManager_->GetParticleManager();

	// メッシュのクリア
	meshManager->ClearMeshBuffers();

	// メッシュの生成
	ModelAsset *sphereModel = modelManager->FindModel("sphere.obj");
	if (sphereModel) {
		meshManager->CreateMesh(sphereModel->modelData.meshes.back().meshName, sphereModel->modelData.meshes.back().mesh);
	}

	// レジストリの生成と初期化
	registry_ = std::make_unique<Registry>();
	renderer->SetRegistry(registry_.get());
	world->SetRegistry(registry_.get());
	skinClusterManager->SetRegistry(registry_.get());
	particleManager->SetRegistry(registry_.get());

	// スプライトマネージャーの生成
	spriteManager_ = std::make_unique<SpriteManager>(textureManager, meshManager, registry_.get());

	// テキストマネージャーの生成
	textManager_ = std::make_unique<TextManager>(registry_.get(), spriteManager_.get());

	// フットプリントマネージャーの生成
	footprintManager_ = std::make_unique<FootprintManager>(registry_.get());
	renderer->SetFootprintManager(footprintManager_.get());

	// デバッグレンダラーの生成
	debugRenderer_ = std::make_unique<DebugRenderer>(world);
	renderer->SetDebugRenderer(debugRenderer_.get());

	// プリミティブジェネレーターの生成
	primitiveGenerator_ = std::make_unique<PrimitiveGenerator>(meshManager);

	// 木の生成器の生成
	treeGenerator_ = std::make_unique<TreeGenerator>(primitiveGenerator_.get(), logStream);

	// エンティティマネージャーの生成
	entityManager_ = std::make_unique<EntityManager>(registry_.get(), modelManager, meshManager, gpuDataPools);

	// システムの生成
	systems_.transformSystem = std::make_unique<TransformSystem>(registry_.get());
	systems_.materialSystem = std::make_unique<MaterialSystem>(registry_.get());
	systems_.leafInfoSystem = std::make_unique<LeafInfoSystem>(registry_.get());
	systems_.instanceDataSystem = std::make_unique<InstanceDataSystem>(registry_.get());
	systems_.drawMeshDataSystem = std::make_unique<DrawMeshDataSystem>(registry_.get(), modelManager, meshManager);
	systems_.cullingObjectDataSystem = std::make_unique<CullingObjectDataSystem>(registry_.get());
	systems_.cameraSystem = std::make_unique<CameraSystem>(registry_.get());
	systems_.physicalSystem = std::make_unique<PhysicalSystem>(registry_.get());
	systems_.collisionSystem = std::make_unique<CollisionSystem>(registry_.get());
	systems_.animationSystem = std::make_unique<AnimationSystem>(registry_.get(), modelManager);
	systems_.aabbRenderSystem = std::make_unique<AABBRenderSystem>(registry_.get(), debugRenderer_.get());
	systems_.sphereRenderSystem = std::make_unique<SphereRenderSystem>(registry_.get(), debugRenderer_.get());
	systems_.planeRenderSystem = std::make_unique<PlaneRenderSystem>(registry_.get(), debugRenderer_.get());
	systems_.obbRenderSystem = std::make_unique<OBBRenderSystem>(registry_.get(), debugRenderer_.get());
	systems_.capsuleRenderSystem = std::make_unique<CapsuleRenderSystem>(registry_.get(), debugRenderer_.get());
	systems_.frustumRenderSystem = std::make_unique<FrustumRenderSystem>(registry_.get(), debugRenderer_.get());
	systems_.skeletonRenderSystem = std::make_unique<SkeletonRenderSystem>(registry_.get(), modelManager, debugRenderer_.get());

	// インスペクターの生成
	inspectors_.entityNameInspector = std::make_unique<EntityNameInspector>(registry_.get());
	inspectors_.blendModeInspector = std::make_unique<BlendModeInspector>(registry_.get());
	inspectors_.modelInspector = std::make_unique<ModelInspector>(registry_.get(), modelManager, meshManager);
	inspectors_.primitiveInspector = std::make_unique<PrimitiveInspector>(registry_.get(), primitiveGenerator_.get(), meshManager);
	inspectors_.spriteInspector = std::make_unique<SpriteInspector>(registry_.get(), textureManager);
	inspectors_.particleGroupInspector = std::make_unique<ParticleGroupInspector>(registry_.get(), textureManager);
	inspectors_.emitterSphereInspector = std::make_unique<EmitterSphereInspector>(registry_.get());
	inspectors_.fieldInspector = std::make_unique<FieldInspector>(registry_.get());
	inspectors_.transformInspector = std::make_unique<TransformInspector>(registry_.get());
	inspectors_.uvTransformInspector = std::make_unique<UVTransformInspector>(registry_.get());
	inspectors_.materialInspector = std::make_unique<MaterialInspector>(registry_.get());
	inspectors_.leafInfoInspector = std::make_unique<LeafInfoInspector>(registry_.get());
	inspectors_.instanceDataInspector = std::make_unique<InstanceDataInspector>(registry_.get());
	inspectors_.cameraInspector = std::make_unique<CameraInspector>(registry_.get());
	inspectors_.directionalLightInspector = std::make_unique<DirectionalLightInspector>(registry_.get());
	inspectors_.pointLightInspector = std::make_unique<PointLightInspector>(registry_.get());
	inspectors_.spotLightInspector = std::make_unique<SpotLightInspector>(registry_.get());
	inspectors_.rigidBodyInspector = std::make_unique<RigidBodyInspector>(registry_.get());
	inspectors_.softBodyInspector = std::make_unique<SoftBodyInspector>(registry_.get());
	inspectors_.treeConfigInspector = std::make_unique<TreeConfigInspector>(registry_.get(), treeGenerator_.get(), primitiveGenerator_.get(), textureManager, entityManager_.get());
	inspectors_.footprintInspector = std::make_unique<FootprintInspector>(registry_.get());
	inspectors_.aabbInspector = std::make_unique<AABBInspector>(registry_.get());
	inspectors_.sphereInspector = std::make_unique<SphereInspector>(registry_.get());
	inspectors_.planeInspector = std::make_unique<PlaneInspector>(registry_.get());
	inspectors_.obbInspector = std::make_unique<OBBInspector>(registry_.get());
	inspectors_.capsuleInspector = std::make_unique<CapsuleInspector>(registry_.get());

	// インスペクターの登録
	componentInspectorRegistry_ = std::make_unique<ComponentInspectorRegistry>(registry_.get());
	componentInspectorRegistry_->RegisterComponent<EntityName>("EntityName", [this](Entity entity) { inspectors_.entityNameInspector->Draw(entity); });
	componentInspectorRegistry_->RegisterComponent<BlendMode>("BlendMode", [this](Entity entity) { inspectors_.blendModeInspector->Draw(entity); });
	componentInspectorRegistry_->RegisterComponent<Model>("Model", [this](Entity entity) { inspectors_.modelInspector->Draw(entity); });
	componentInspectorRegistry_->RegisterComponent<Primitive>("Primitive", [this](Entity entity) { inspectors_.primitiveInspector->Draw(entity); });
	componentInspectorRegistry_->RegisterComponent<Sprite>("Sprite", [this](Entity entity) { inspectors_.spriteInspector->Draw(entity); });
	componentInspectorRegistry_->RegisterComponent<ParticleGroup>("ParticleGroup", [this](Entity entity) { inspectors_.particleGroupInspector->Draw(entity); });
	componentInspectorRegistry_->RegisterComponent<EmitterSphere>("EmitterSphere", [this](Entity entity) { inspectors_.emitterSphereInspector->Draw(entity); });
	componentInspectorRegistry_->RegisterComponent<Field>("Field", [this](Entity entity) { inspectors_.fieldInspector->Draw(entity); });
	componentInspectorRegistry_->RegisterComponent<EulerTransform>("EulerTransform", [this](Entity entity) { inspectors_.transformInspector->DrawEulerTransform(entity); });
	componentInspectorRegistry_->RegisterComponent<QuaternionTransform>("QuaternionTransform", [this](Entity entity) { inspectors_.transformInspector->DrawQuaternionTransform(entity); });
	componentInspectorRegistry_->RegisterComponent<CommonTransform>("CommonTransform", [this](Entity entity) { inspectors_.transformInspector->DrawCommonTransform(entity); });
	componentInspectorRegistry_->RegisterComponent<UVTransform>("UVTransform", [this](Entity entity) { inspectors_.uvTransformInspector->Draw(entity); });
	componentInspectorRegistry_->RegisterComponent<MaterialForCPU>("Material", [this](Entity entity) { inspectors_.materialInspector->Draw(entity); });
	componentInspectorRegistry_->RegisterComponent<LeafInfoForCPU>("LeafInfo", [this](Entity entity) { inspectors_.leafInfoInspector->Draw(entity); });
	componentInspectorRegistry_->RegisterComponent<InstanceDataForCPU>("InstanceData", [this](Entity entity) { inspectors_.instanceDataInspector->Draw(entity); });
	componentInspectorRegistry_->RegisterComponent<Camera>("Camera", [this](Entity entity) { inspectors_.cameraInspector->Draw(entity); });
	componentInspectorRegistry_->RegisterComponent<DirectionalLight>("DirectionalLight", [this](Entity entity) { inspectors_.directionalLightInspector->Draw(entity); });
	componentInspectorRegistry_->RegisterComponent<PointLight>("PointLight", [this](Entity entity) { inspectors_.pointLightInspector->Draw(entity); });
	componentInspectorRegistry_->RegisterComponent<SpotLight>("SpotLight", [this](Entity entity) { inspectors_.spotLightInspector->Draw(entity); });
	componentInspectorRegistry_->RegisterComponent<RigidBody>("RigidBody", [this](Entity entity) { inspectors_.rigidBodyInspector->Draw(entity); });
	componentInspectorRegistry_->RegisterComponent<SoftBodyDataForCPU>("SoftBodyDataForCPU", [this](Entity entity) { inspectors_.softBodyInspector->Draw(entity); });
	componentInspectorRegistry_->RegisterComponent<TreeConfig>("TreeConfig", [this](Entity entity) { inspectors_.treeConfigInspector->Draw(entity); });
	componentInspectorRegistry_->RegisterComponent<Footprint>("Footprint", [this](Entity entity) { inspectors_.footprintInspector->Draw(entity); });
	componentInspectorRegistry_->RegisterComponent<Collision::AABB>("AABB", [this](Entity entity) { inspectors_.aabbInspector->Draw(entity); });
	componentInspectorRegistry_->RegisterComponent<Collision::Sphere>("Sphere", [this](Entity entity) { inspectors_.sphereInspector->Draw(entity); });
	componentInspectorRegistry_->RegisterComponent<Collision::Plane>("Plane", [this](Entity entity) { inspectors_.planeInspector->Draw(entity); });
	componentInspectorRegistry_->RegisterComponent<Collision::OBB>("OBB", [this](Entity entity) { inspectors_.obbInspector->Draw(entity); });
	componentInspectorRegistry_->RegisterComponent<Collision::Capsule>("Capsule", [this](Entity entity) { inspectors_.capsuleInspector->Draw(entity); });
	componentInspectorRegistry_->RegisterTagComponent<MainCamera>("MainCamera");
	componentInspectorRegistry_->RegisterTagComponent<RenderingCamera>("RenderingCamera");
	componentInspectorRegistry_->RegisterTagComponent<UseCulling>("UseCulling");
	componentInspectorRegistry_->RegisterTagComponent<DirtyTransform>("DirtyTransform");
	componentInspectorRegistry_->RegisterTagComponent<NoCollision>("NoCollision");
	componentInspectorRegistry_->RegisterTagComponent<AABBRenderer>("AABBRenderer");
	componentInspectorRegistry_->RegisterTagComponent<SphereRenderer>("SphereRenderer");
	componentInspectorRegistry_->RegisterTagComponent<PlaneRenderer>("PlaneRenderer");
	componentInspectorRegistry_->RegisterTagComponent<OBBRenderer>("OBBRenderer");
	componentInspectorRegistry_->RegisterTagComponent<CapsuleRenderer>("CapsuleRenderer");
	componentInspectorRegistry_->RegisterTagComponent<FrustumRenderer>("FrustumRenderer");
	componentInspectorRegistry_->RegisterTagComponent<SkeletonRenderer>("SkeletonRenderer");

	// 選択テキストの生成
	selection_ = std::make_unique<SelectionContext>();

	// 階層ウィンドウの生成
	windows_.hierarchyWindow = std::make_unique<HierarchyWindow>(registry_.get(), selection_.get());

	// インスペクタウィンドウの生成
	windows_.inspectorWindow = std::make_unique<InspectorWindow>(registry_.get(), componentInspectorRegistry_.get(), selection_.get());

	// シーンビューウィンドウの生成
	windows_.sceneViewWindow = std::make_unique<SceneViewWindow>(registry_.get(), device, world, selection_.get());

	// ゲームビューウィンドウの生成
	windows_.gameViewWindow = std::make_unique<GameViewWindow>(registry_.get(), device, world);

	// メインカメラの生成と初期化
	Entity cameraEntity = registry_->GenerateEntity();
	SetCameraEntity(CameraType::kMainCamera, cameraEntity);
	registry_->AddComponent(cameraEntity, EntityName{ .value = "MainCamera" });
	registry_->AddComponent(cameraEntity, Camera{});
	registry_->AddComponent(cameraEntity, QuaternionTransform{ .translate = { .y = 5.0f, .z = -10.0f } });
	registry_->AddComponent(cameraEntity, CommonTransform{ .rotateMatrix = LookAt({ .y = 5.0f, .z = -10.0f },{},{ .y = 1.0f }) });
	registry_->AddComponent(cameraEntity, RenderingCamera{});
	registry_->AddComponent(cameraEntity, MainCamera{});
	registry_->AddComponent(cameraEntity, FrustumRenderer{});
	systems_.transformSystem->MarkDirty(cameraEntity);

	// デバッグカメラの生成と初期化
	cameraEntity = registry_->GenerateEntity();
	SetCameraEntity(CameraType::kDebugCamera, cameraEntity);
	registry_->AddComponent(cameraEntity, EntityName{ .value = "DebugCamera" });
	registry_->AddComponent(cameraEntity, Camera{});
	registry_->AddComponent(cameraEntity, QuaternionTransform{ .translate = { .y = 5.0f, .z = -10.0f } });
	registry_->AddComponent(cameraEntity, CommonTransform{ .rotateMatrix = LookAt({ .y = 5.0f, .z = -10.0f },{},{ .y = 1.0f }) });
	systems_.transformSystem->MarkDirty(cameraEntity);

	// 平行光源の生成と初期化
	directionalLightEntity_ = registry_->GenerateEntity();
	registry_->AddComponent(directionalLightEntity_, EntityName{ .value = "DirectionalLight" });
	registry_->AddComponent(directionalLightEntity_, DirectionalLight{});

	// ビットマップフォントの初期化
	bitmapFont_ = std::make_unique<BitmapFont>(registry_.get(), spriteManager_.get());

	// フェードの初期化
	fade_ = std::make_unique<Fade>(registry_.get(), spriteManager_.get());

	// グリッドの生成
	grid_ = std::make_unique<Grid>(debugRenderer_.get());
	grid_->Initialize();

	// デバッグカメラの生成と初期化
	debugCamera_ = std::make_unique<DebugCamera>(registry_.get(), input);
	debugCamera_->Initialize(GetCameraEntity(CameraType::kDebugCamera));

	// GPUデータプールのクリア
	gpuDataPools->transformDataPool->Clear();
	gpuDataPools->materialPool->Clear();
	gpuDataPools->leafInfoPool->Clear();
	gpuDataPools->instanceDataPool->Clear();
	gpuDataPools->drawMeshDataPool->Clear();
	gpuDataPools->meshInfoForAABBPool->Clear();
	gpuDataPools->cullingObjectDataPool->Clear();
	gpuDataPools->vertexDataForAABBPool->Clear();

	// 派生クラスの初期化処理の呼び出し
	OnInitialize();

	// パーティクルの初期化
	renderer->InitializeParticle();
}

void BaseScene::Update(float deltaTime) {
	Renderer *renderer = sceneManager_->GetRenderer();
	World *world = sceneManager_->GetWorld();
	GPUDataPools *gpuDataPools = sceneManager_->GetGPUDataPools();
	SkinClusterManager *skinClusterManager = sceneManager_->GetSkinClusterManager();
	ParticleManager *particleManager = sceneManager_->GetParticleManager();

#ifdef USE_IMGUI
	// ワールドの編集
	world->Edit();
	ImGui::Text("TransformCount: %u", gpuDataPools->transformDataPool->GetCount());
	ImGui::Text("MaterialCount: %u", gpuDataPools->materialPool->GetCount());
	ImGui::Text("LeafInfoCount: %u", gpuDataPools->leafInfoPool->GetCount());
	ImGui::Text("InstanceCount: %u", gpuDataPools->instanceDataPool->GetCount());
	ImGui::Text("MeshCount: %u", gpuDataPools->drawMeshDataPool->GetCount());
	ImGui::Text("ObjectCount: %u", gpuDataPools->cullingObjectDataPool->GetCount());
	ImGui::Text("VertexCount: %u", gpuDataPools->vertexDataForAABBPool->GetCount());

	// ウィンドウの表示切り替え
	windows_.hierarchyWindow->Edit();
	windows_.inspectorWindow->Edit();
	windows_.sceneViewWindow->Edit();
	windows_.gameViewWindow->Edit();
	renderer->SetSceneViewVisible(windows_.sceneViewWindow->IsOpen());
	renderer->SetGameViewVisible(windows_.gameViewWindow->IsOpen());

	// グリッドの編集
	grid_->Edit();

	// デバッグカメラの切り替え
	if (ImGui::Checkbox("DebugCameraActive", &isDebugCameraActive_)) {
		if (isDebugCameraActive_) {
			debugCamera_->Reset();
			systems_.cameraSystem->SwitchRenderingCamera(GetCameraEntity(CameraType::kDebugCamera));
		} else {
			systems_.cameraSystem->SwitchRenderingCamera(GetCameraEntity(CameraType::kMainCamera));
		}
	}

	// デバッグカメラの編集
	debugCamera_->Edit("DebugCamera");

	// フットプリント数のデバッグ表示
	footprintManager_->Debug();

	// ライン数のデバッグ表示
	debugRenderer_->Debug();

	// 階層ウィンドウの描画
	windows_.hierarchyWindow->Draw();

	// インスペクタウィンドウの描画
	windows_.inspectorWindow->Draw();

	// シーンビューウィンドウの描画
	windows_.sceneViewWindow->Draw();

	// ゲームビューウィンドウの描画
	windows_.gameViewWindow->Draw();
#endif // USE_IMGUI

	// デバッグレンダラーのフレーム開始
	debugRenderer_->BeginFrame();

	// グリッドの描画
	grid_->Update();

	// デバッグカメラの更新
	if (isDebugCameraActive_) {
		debugCamera_->Update();
	}

	// 派生クラスの更新処理の呼び出し
	OnUpdate(deltaTime);

	// スプライトの更新
	spriteManager_->UpdateSprite();

	// アニメーションの更新
	systems_.animationSystem->Update(deltaTime);

	// 物理システムの更新
	systems_.physicalSystem->Update(deltaTime);

	// ワールド行列の更新
	systems_.transformSystem->Update();

	// コリジョンシステムの更新
	systems_.collisionSystem->Update();

	// スキンクラスターの更新
	skinClusterManager->Update();

	// 球状エミッターの更新
	particleManager->UpdateEmitterSphere(deltaTime);

	// ワールド変換後処理の呼び出し
	OnAfterTransform();

	// 球のデバッグ描画の更新
	systems_.sphereRenderSystem->Update();

	// AABBのデバッグ描画の更新
	systems_.aabbRenderSystem->Update();

	// 平面のデバッグ描画の更新
	systems_.planeRenderSystem->Update();

	// OBBのデバッグ描画の更新
	systems_.obbRenderSystem->UpdateOrientations();
	systems_.obbRenderSystem->Update();

	// カプセルのデバッグ描画の更新
	systems_.capsuleRenderSystem->Update();

	// 視錐台のデバッグ描画の更新
	systems_.frustumRenderSystem->Update();

	// スケルトンのデバッグ描画の更新
	systems_.skeletonRenderSystem->Update();
	
	// GPUデータの転送
	systems_.transformSystem->TransferTransformData(*gpuDataPools->transformDataPool);
	systems_.materialSystem->TransferMaterial(*gpuDataPools->materialPool);
	systems_.leafInfoSystem->TransferLeafInfo(*gpuDataPools->leafInfoPool);
	systems_.instanceDataSystem->TransferInstanceData(*gpuDataPools->instanceDataPool);
	systems_.drawMeshDataSystem->TransferDrawMeshData(*gpuDataPools);
	systems_.cullingObjectDataSystem->TransferCullingObjectData(*gpuDataPools->cullingObjectDataPool);

	// ワールドの更新
	world->Update(deltaTime);

	// デバッグレンダラーのフレーム終了
	debugRenderer_->EndFrame();
}

void BaseScene::EndFrame() {
	// DirtyComponentのクリア
	registry_->ClearComponent<DirtyTransform>();
	registry_->ClearComponent<TransformData>();
	registry_->ClearComponent<MaterialForGPU>();
	registry_->ClearComponent<LeafInfoForGPU>();
	registry_->ClearComponent<InstanceDataForGPU>();
	registry_->ClearComponent<MeshInfoForAABB>();
	registry_->ClearComponent<DrawMeshData>();
	registry_->ClearComponent<CullingObjectData>();
	registry_->ClearComponent<VertexDataForAABB>();
}