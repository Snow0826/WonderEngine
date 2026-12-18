#pragma once
#include <Vector3.h>
#include <Quaternion.h>
#include <Entity.h>
#include <string>

class Registry;
class ModelManager;
class MeshManager;
struct GPUDataPools;
struct Model;
struct Primitive;
struct Material;
struct LeafInfo;

/// @brief エンティティマネージャー
class EntityManager {
public:
	/// @brief コンストラクタ
	/// @param registry レジストリ
	/// @param modelManager モデルマネージャー
	/// @param meshManager メッシュマネージャー
	/// @param gpuDataPools GPUデータプール群
	EntityManager(Registry *registry, ModelManager *modelManager, MeshManager *meshManager, GPUDataPools *gpuDataPools) : registry_(registry), modelManager_(modelManager), meshManager_(meshManager), gpuDataPools_(gpuDataPools) {}

	/// @brief モデルエンティティ作成
	/// @param model モデル
	/// @return 作成されたモデルエンティティID
	Entity CreateModelEntity(const Model &model);

	/// @brief プリミティブエンティティ作成
	/// @param primitive プリミティブ
	/// @return 作成されたプリミティブエンティティID
	Entity CreatePrimitiveEntity(const Primitive &primitive);

	/// @brief マテリアルエンティティ作成
	/// @param material マテリアル
	/// @return 作成されたマテリアルエンティティID
	Entity CreateMaterialEntity(const Material &material);

	/// @brief 葉情報エンティティ作成
	/// @param leafInfo 葉情報
	/// @return 作成された葉情報エンティティID
	Entity CreateLeafInfoEntity(const LeafInfo &leafInfo);

	/// @brief 枝のエンティティ作成
	/// @param primitive プリミティブ
	/// @param materialEntity マテリアルエンティティID
	/// @param position 位置
	/// @return 作成された枝のエンティティID
	Entity CreateBranchEntity(const Primitive &primitive, Entity materialEntity, const Vector3 &position = { 0.0f, 0.0f, 0.0f });

	/// @brief 葉のエンティティ作成
	/// @param primitive プリミティブ
	/// @param materialEntity マテリアルエンティティID
	/// @param leafInfoEntity 葉情報エンティティID
	/// @param position 位置
	/// @param rotation 回転
	/// @param branchEntity 枝のエンティティID
	/// @param leafCount 葉の数
	/// @return 作成された葉のエンティティID
	Entity CreateLeafEntity(const Primitive &primitive, Entity materialEntity, Entity leafInfoEntity, const Vector3 &position = { 0.0f, 0.0f, 0.0f }, const Quaternion &rotation = Quaternion::IdentityQuaternion(), Entity branchEntity = 0, uint32_t leafCount = 1);

	/// @brief エンティティ削除
	/// @param entity 削除するエンティティID
	void DestroyEntity(Entity entity);

private:
	/// @brief 描画用データを確保してエンティティに追加
	/// @param entity エンティティID
	/// @param meshName メッシュ名
	bool AttachDrawMeshData(Entity entity, const std::string &meshName);

	Registry *registry_ = nullptr;			// レジストリ
	ModelManager *modelManager_ = nullptr;	// モデルマネージャー
	MeshManager *meshManager_ = nullptr;	// メッシュマネージャー
	GPUDataPools *gpuDataPools_ = nullptr;	// GPUデータプール群
	uint32_t modelEntityCounter_ = 0;		// モデルエンティティカウンター
	uint32_t primitiveEntityCounter_ = 0;	// プリミティブエンティティカウンター
	uint32_t materialEntityCounter_ = 0;	// マテリアルエンティティカウンター
	uint32_t leafInfoEntityCounter_ = 0;	// 葉情報エンティティカウンター
	uint32_t branchEntityCounter_ = 0;		// 枝のエンティティカウンター
	uint32_t leafEntityCounter_ = 0;		// 葉のエンティティカウンター
};
