#pragma once
#include <Transform.h>

/// @brief カリングオブジェクトデータコンフィグ
struct CullingObjectDataConfig final {
	QuaternionTransform transform;	// 変換データ
	Entity drawMeshDataEntity = std::numeric_limits<Entity>::max();	// 描画メッシュデータエンティティID
	Entity instanceDataEntity = std::numeric_limits<Entity>::max();	// インスタンスデータエンティティID
	Entity subObjectDrawMeshDataEntity = std::numeric_limits<Entity>::max();	// サブオブジェクト描画メッシュデータエンティティID
	Entity subObjectInstanceDataEntity = std::numeric_limits<Entity>::max();	// サブオブジェクトインスタンスデータエンティティID
	uint32_t instanceCount = 0;	// インスタンス数
};

class Registry;
class ModelManager;
class MeshManager;
struct GPUDataPools;
struct Model;
struct Primitive;
struct MaterialForCPU;
struct LeafInfoForCPU;
struct InstanceDataForCPU;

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

	/// @brief オイラー角変換データエンティティ作成
	/// @param eulerTransform オイラー角変換データ
	/// @return 作成されたオイラー角変換データエンティティID
	Entity CreateEulerTransformEntity(const EulerTransform &eulerTransform);

	/// @brief クォータニオン変換データエンティティ作成
	/// @param quaternionTransform クォータニオン変換データ
	/// @return 作成されたクォータニオン変換データエンティティID
	Entity CreateQuaternionTransformEntity(const QuaternionTransform &quaternionTransform);

	/// @brief マテリアルエンティティ作成
	/// @param material マテリアル
	/// @return 作成されたマテリアルエンティティID
	Entity CreateMaterialEntity(const MaterialForCPU &material);

	/// @brief 葉情報エンティティ作成
	/// @param leafInfo 葉情報
	/// @return 作成された葉情報エンティティID
	Entity CreateLeafInfoEntity(const LeafInfoForCPU &leafInfo);

	/// @brief インスタンスデータエンティティ作成
	/// @param instanceData インスタンスデータ
	/// @return 作成されたインスタンスデータエンティティID
	Entity CreateInstanceDataEntity(const InstanceDataForCPU &instanceData);

	/// @brief 木のエンティティ作成
	/// @param config カリングオブジェクトデータコンフィグ
	/// @return 作成された木のエンティティID
	Entity CreateTreeEntity(const CullingObjectDataConfig &config);

	/// @brief エンティティ削除
	/// @param entity 削除するエンティティID
	void DestroyEntity(Entity entity);

private:
	/// @brief 描画用データを確保してエンティティに追加
	/// @param entity エンティティID
	/// @param meshName メッシュ名
	bool AttachDrawMeshData(Entity entity, const std::string &meshName);

	Registry *registry_ = nullptr;					// レジストリ
	ModelManager *modelManager_ = nullptr;			// モデルマネージャー
	MeshManager *meshManager_ = nullptr;			// メッシュマネージャー
	GPUDataPools *gpuDataPools_ = nullptr;			// GPUデータプール群
	uint32_t modelEntityCounter_ = 0;				// モデルエンティティカウンター
	uint32_t primitiveEntityCounter_ = 0;			// プリミティブエンティティカウンター
	uint32_t eulerTransformEntityCounter_ = 0;		// オイラー角変換データエンティティカウンター
	uint32_t quaternionTransformEntityCounter_ = 0;	// クォータニオン変換データエンティティカウンター
	uint32_t materialEntityCounter_ = 0;			// マテリアルエンティティカウンター
	uint32_t leafInfoEntityCounter_ = 0;			// 葉情報エンティティカウンター
	uint32_t instanceDataEntityCounter_ = 0;		// インスタンスデータエンティティカウンター
	uint32_t treeEntityCounter_ = 0;				// 枝のエンティティカウンター
};