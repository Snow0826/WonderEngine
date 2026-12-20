#include "SceneManager.h"
#include "GameScene.h"
#include "TestScene.h"
#include "Renderer.h"
#include "World.h"
#include "GPUDataIndexPool.h"
#include "Audio.h"
#include "Texture.h"
#include "SkinCluster.h"
#include "Model.h"
#include "Particle.h"
#include "Material.h"
#include "LeafInfo.h"
#include "InstanceData.h"
#include "DrawMeshData.h"
#include "CullingObjectData.h"
#include "CPUTimer.h"
#include "Logger.h"
#include <cassert>

SceneManager::SceneManager() = default;
SceneManager::~SceneManager() = default;

void SceneManager::Initialize(Device *device, Input *input, Audio *audio, Renderer *renderer, std::ofstream *logStream) {
	// デバイスの設定
	assert(device);
	device_ = device;

	// 入力の設定
	assert(input);
	input_ = input;

	// オーディオの設定
	assert(audio);
	audio_ = audio;

	// レンダラーの設定
	assert(renderer);
	renderer_ = renderer;

	// ログストリームの設定
	assert(logStream);
	logStream_ = logStream;

	// テクスチャの読み込み
	CPUTimer timer;
	timer.Begin();
	textureManager_ = std::make_unique<TextureManager>(device_, logStream_);
	renderer_->SetTextureManager(textureManager_.get());
	textureManager_->LoadTexture("kloofendal_48d_partly_cloudy_puresky_2k.dds");
	textureManager_->LoadTexture("grass_ground_diff_1k.jpg");
	textureManager_->LoadTexture("Bark001_1K-JPG_Color.jpg");
	textureManager_->LoadTexture("footprintMap.png");
	textureManager_->LoadTexture("white8x8.png");
	textureManager_->LoadTexture("noise0.png");
	textureManager_->LoadTexture("noise1.png");
	timer.End();
	Logger::Log(*logStream_, "Loaded textures: " + std::to_string(timer.GetMs()) + " ms\n");

	// メッシュマネージャーの生成
	meshManager_ = std::make_unique<MeshManager>(device_, logStream_);
	renderer_->SetMeshManager(meshManager_.get());

	// スキンクラスターマネージャーの生成
	skinClusterManager_ = std::make_unique<SkinClusterManager>(device_, meshManager_.get(), logStream_);
	renderer_->SetSkinClusterManager(skinClusterManager_.get());

	// モデルの読み込み
	timer.Begin();
	modelManager_ = std::make_unique<ModelManager>(meshManager_.get(), skinClusterManager_.get(), logStream_);
	modelManager_->LoadModel("sphere.obj");
	skinClusterManager_->SetModelManager(modelManager_.get());
	renderer_->SetModelManager(modelManager_.get());
	timer.End();
	Logger::Log(*logStream_, "Loaded models: " + std::to_string(timer.GetMs()) + " ms\n");

	// パーティクルグループの作成
	timer.Begin();
	particleManager_ = std::make_unique<ParticleManager>(device_, textureManager_.get(), meshManager_.get(), logStream_);
	renderer_->SetParticleManager(particleManager_.get());
	timer.End();
	Logger::Log(*logStream_, "Loaded particle systems: " + std::to_string(timer.GetMs()) + " ms\n");

	// ワールドの生成
	timer.Begin();
	world_ = std::make_unique<World>(device_, meshManager_.get(), modelManager_.get(), skinClusterManager_.get(), *logStream_);
	renderer_->SetWorld(world_.get());
	timer.End();
	Logger::Log(*logStream_, "Created World: " + std::to_string(timer.GetMs()) + " ms\n");

	// GPUデータプール群の生成
	timer.Begin();
	constexpr uint32_t kMaxTransform = 12000000;	// 最大変換データ数
	constexpr uint32_t kMaxMaterial = 10;			// 最大マテリアル数
	constexpr uint32_t kMaxVertices = 1000000;		// 最大頂点数
	gpuDataPools_ = std::make_unique<GPUDataPools>();
	gpuDataPools_->transformDataPool = std::make_unique<GPUDataIndexPool<TransformData>>(device, kMaxTransform, "Transform", *logStream);
	gpuDataPools_->materialPool = std::make_unique<GPUDataIndexPool<MaterialForGPU>>(device, kMaxMaterial, "Material", *logStream);
	gpuDataPools_->leafInfoPool = std::make_unique<GPUDataIndexPool<LeafInfoForGPU>>(device, kMaxMaterial, "LeafInfo", *logStream);
	gpuDataPools_->instanceDataPool = std::make_unique<GPUDataIndexPool<InstanceDataForGPU>>(device, world_->GetMaxInstances(), "InstanceData", *logStream);
	gpuDataPools_->meshInfoForAABBPool = std::make_unique<GPUDataIndexPool<MeshInfoForAABB>>(device, world_->GetMaxMeshes(), "MeshInfoForAABB", *logStream);
	gpuDataPools_->drawMeshDataPool = std::make_unique<GPUDataIndexPool<DrawMeshData>>(device, world_->GetMaxMeshes(), "DrawMeshData", *logStream);
	gpuDataPools_->cullingObjectDataPool = std::make_unique<GPUDataIndexPool<CullingObjectData>>(device, world_->GetMaxObject(), "CullingObjectData", *logStream);
	gpuDataPools_->vertexDataForAABBPool = std::make_unique<GPUDataRangePool<VertexDataForAABB>>(device, kMaxVertices, "VertexDataForAABB", *logStream);
	renderer_->SetGPUDataPools(gpuDataPools_.get());
	timer.End();
	Logger::Log(*logStream_, "Created GPUDataPools: " + std::to_string(timer.GetMs()) + " ms\n");

	// 現在のシーンの初期化
	currentScene_ = std::make_unique<GameScene>();
	currentScene_->Initialize(this);
}

void SceneManager::Update(float deltaTime) {
	currentScene_->Update(deltaTime);

	if (nextScene_) {
		// 新しいシーンを設定
		currentScene_ = std::move(nextScene_);

		// 新しいシーンの初期化
		currentScene_->Initialize(this);
		currentScene_->Update(deltaTime);
	}
}

void SceneManager::EndFrame() {
	currentScene_->EndFrame();
}

void SceneManager::SetNextScene(std::unique_ptr<BaseScene> nextScene) {
	nextScene_ = std::move(nextScene);
}
