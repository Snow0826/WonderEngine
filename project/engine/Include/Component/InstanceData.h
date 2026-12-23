#pragma once
#include <Entity.h>
#include <limits>

/// @brief インスタンスデータ(CPU)
struct InstanceDataForCPU final {
	Entity transformEntity = std::numeric_limits<Entity>::max();		// 変換データエンティティ
	Entity parentTransformEntity = std::numeric_limits<Entity>::max();	// 親変換データエンティティ
	Entity materialEntity = std::numeric_limits<Entity>::max();			// マテリアルエンティティ
	Entity leafInfoEntity = std::numeric_limits<Entity>::max();			// 葉情報エンティティ
};

/// @brief インスタンスデータ(GPU)
struct InstanceDataForGPU final {
	uint32_t transformIndex = std::numeric_limits<uint32_t>::max();			// 変換データインデックス
	uint32_t parentTransformIndex = std::numeric_limits<uint32_t>::max();	// 親変換データインデックス
	uint32_t materialIndex = std::numeric_limits<uint32_t>::max();			// マテリアルインデックス
	uint32_t leafInfoIndex = std::numeric_limits<uint32_t>::max();			// 葉情報インデックス
};

class Registry;
template<typename T>
class GPUDataIndexPool;

/// @brief インスタンスデータシステム
class InstanceDataSystem final {
public:
	/// @brief コンストラクタ
	/// @param registry レジストリ
	InstanceDataSystem(Registry *registry) : registry_(registry) {}

	/// @brief インスタンスデータの転送
	/// @param pool インスタンスデータプール
	void TransferInstanceData(GPUDataIndexPool<InstanceDataForGPU> &pool);

	/// @brief インスタンスデータ(CPU)からインスタンスデータ(GPU)への変換
	/// @param instanceDataForCPU インスタンスデータ(CPU)
	/// @return インスタンスデータ(GPU)
	InstanceDataForGPU InstanceDataForCPUToInstanceDataForGPU(const InstanceDataForCPU &instanceDataForCPU);

private:
	Registry *registry_ = nullptr;	// レジストリ
};

/// @brief インスタンスデータインスペクター
class InstanceDataInspector final {
public:
	/// @brief コンストラクタ
	/// @param registry レジストリ
	InstanceDataInspector(Registry *registry) : registry_(registry) {}

	/// @brief インスタンスデータインスペクターの描画
	/// @param entity エンティティ
	void Draw(Entity entity);

private:
	Registry *registry_ = nullptr;	// レジストリ
};