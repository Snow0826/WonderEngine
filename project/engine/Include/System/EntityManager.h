#pragma once
#include <Vector3.h>
#include <Quaternion.h>

class Registry;
struct GPUDataPools;
struct Primitive;

/// @brief エンティティマネージャー
class EntityManager {
public:
	/// @brief コンストラクタ
	/// @param registry レジストリ
	/// @param gpuDataPools GPUデータプール群
	EntityManager(Registry *registry, GPUDataPools *gpuDataPools) : registry_(registry), gpuDataPools_(gpuDataPools) {}

	/// @brief マテリアルエンティティ作成
	/// @param textureHandle テクスチャハンドル
	/// @return 作成されたマテリアルエンティティID
	uint32_t CreateMaterialEntity(uint32_t textureHandle);

	/// @brief 枝のエンティティ作成
	/// @param primitive プリミティブ
	/// @param materialEntity マテリアルエンティティID
	/// @param position 位置
	/// @return 作成された枝のエンティティID
	uint32_t CreateBranchEntity(const Primitive &primitive, uint32_t materialEntity, const Vector3 &position = { 0.0f, 0.0f, 0.0f });

	/// @brief 葉のエンティティ作成
	/// @param primitive プリミティブ
	/// @param materialEntity マテリアルエンティティID
	/// @param position 位置
	/// @param rotation 回転
	/// @param branchEntity 枝のエンティティID
	/// @param leafCount 葉の数
	/// @return 作成された葉のエンティティID
	uint32_t CreateLeafEntity(const Primitive &primitive, uint32_t materialEntity, const Vector3 &position = { 0.0f, 0.0f, 0.0f }, const Quaternion &rotation = Quaternion::IdentityQuaternion(), uint32_t branchEntity = 0, uint32_t leafCount = 1);

	/// @brief エンティティ削除
	/// @param entity 削除するエンティティID
	void DestroyEntity(uint32_t entity);

private:
	Registry *registry_ = nullptr;			// レジストリ
	GPUDataPools *gpuDataPools_ = nullptr;	// GPUデータプール群
	uint32_t branchEntityCounter_ = 0;		// 枝のエンティティカウンター
	uint32_t leafEntityCounter_ = 0;		// 葉のエンティティカウンター
};