#pragma once
#include <cstdint>

/// @brief インスタンスデータ
struct InstanceData final {
	uint32_t transformIndex = 0;	// 変換データインデックス
	uint32_t materialIndex = 0;		// マテリアルインデックス
};

/// @brief インスタンスデータが変更されたフラグ
struct DirtyInstanceData final {};

class Registry;
template<typename T>
class GPUDataPool;

/// @brief インスタンスデータシステム
class InstanceDataSystem final {
public:
	/// @brief コンストラクタ
	/// @param registry レジストリ
	InstanceDataSystem(Registry *registry) : registry_(registry) {}

	/// @brief インスタンスデータの転送
	/// @param pool インスタンスデータプール
	void TransferInstanceData(GPUDataPool<InstanceData> &pool);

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
	void Draw(uint32_t entity);

private:
	Registry *registry_ = nullptr;	// レジストリ
};