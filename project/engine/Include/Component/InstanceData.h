#pragma once
#include <Entity.h>

/// @brief インスタンスデータ
struct InstanceData final {
	uint32_t transformIndex = 0;	// 変換データインデックス
	uint32_t materialIndex = 0;		// マテリアルインデックス
	uint32_t leafInfoIndex = 0;		// 葉情報インデックス
};

/// @brief インスタンスデータが変更されたフラグ
struct DirtyInstanceData final {};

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
	void TransferInstanceData(GPUDataIndexPool<InstanceData> &pool);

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