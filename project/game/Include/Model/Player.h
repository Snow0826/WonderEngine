#pragma once
#include <Vector2.h>
#include <Entity.h>
#include <IndexAllocator.h>

class Registry;
class ModelManager;
class MeshManager;
class FootprintManager;
struct GPUDataPools;
struct MaterialForGPU;

/// @brief プレイヤー
class Player {
public:
	/// @brief コンストラクタ
	/// @param registry レジストリ
	/// @param modelManager モデルマネージャー
	/// @param meshManager メッシュマネージャー
	/// @param instanceAllocator インスタンスアロケータ
	/// @param footprintManager フットプリントマネージャー
	/// @param gpuDataPools GPUデータプール
	Player(Registry *registry, ModelManager *modelManager, MeshManager *meshManager, FootprintManager *footprintManager, GPUDataPools *gpuDataPools)
		: registry_(registry), modelManager_(modelManager), meshManager_(meshManager), footprintManager_(footprintManager), gpuDataPools_(gpuDataPools) {
	}

	/// @brief 初期化
	/// @param materialEntity マテリアルエンティティ
	void Initialize(Index<MaterialForGPU> materialIndex);

	/// @brief 更新
	/// @param deltaTime デルタタイム
	void Update(float deltaTime);

	/// @brief 移動
	/// @param x x座標の移動量
	/// @param z z座標の移動量
	void Move(float x, float z) { move_.x = x; move_.y = z; }

	/// @brief 移動量のクリア
	void ClearMove() { move_ = { 0.0f, 0.0f }; }

	/// @brief カメラエンティティの設定
	/// @param cameraEntity カメラエンティティ
	void SetCameraEntity(Entity cameraEntity) { cameraEntity_ = cameraEntity; }

	/// @brief エンティティIDの取得
	/// @return エンティティID
	Entity GetEntity() const { return entity_; }

private:
	Registry *registry_ = nullptr;					// レジストリ
	ModelManager *modelManager_ = nullptr;			// モデルマネージャー
	MeshManager *meshManager_ = nullptr;			// メッシュマネージャー
	FootprintManager *footprintManager_ = nullptr;	// フットプリントマネージャー
	GPUDataPools *gpuDataPools_ = nullptr;			// GPUデータプール
	Entity entity_ = 0;								// プレイヤーのエンティティID
	Entity cameraEntity_ = 0;						// カメラのエンティティID
	Vector2 move_ = { 0.0f, 0.0f };					// 移動方向
};