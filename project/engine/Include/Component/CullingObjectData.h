#pragma once
#include "MeshType.h"
#include "BlendMode.h"
#include "Transform.h"

/// @brief カリングメッシュデータ(GPU)
struct CullingMeshData final {
	MeshType meshType;		// メッシュタイプ
	BlendMode blendMode;	// ブレンドモード
	uint32_t meshIndex = std::numeric_limits<uint32_t>::max();	// メッシュインデックス
};

/// @brief カリングサブオブジェクトデータ(GPU)
struct CullingSubObjectData final {
	CullingMeshData cullingMeshData;	// カリングメッシュデータ
	uint32_t instanceOffset = std::numeric_limits<uint32_t>::max();	// インスタンスオフセット
	uint32_t instanceCount = 0;	// インスタンス数
};

/// @brief カリングオブジェクトデータ(GPU)
struct CullingObjectData final {
	QuaternionTransform transform;		// 変換データ
	CullingMeshData cullingMeshData;	// カリングメッシュデータ
	uint32_t instanceIndex = std::numeric_limits<uint32_t>::max();	// インスタンスインデックス
	uint32_t useCulling = 0;	// カリングを使用するか
	uint32_t hasSubObject = 0;	// サブオブジェクトを持つか
	CullingSubObjectData cullingSubObjectData;	// カリングサブオブジェクトデータ
};

class Registry;
template<typename T>
class GPUDataIndexPool;

/// @brief カリングオブジェクトデータシステム
class CullingObjectDataSystem final {
public:
	/// @brief コンストラクタ
	/// @param registry レジストリ
	/// @param modelManager モデルマネージャー
	/// @param meshManager メッシュマネージャー
	CullingObjectDataSystem(Registry *registry) : registry_(registry) {}

	/// @brief カリングオブジェクトデータの転送
	/// @param gpuDataPools GPUデータプール群
	void TransferCullingObjectData(GPUDataIndexPool<CullingObjectData> &pool);

private:
	Registry *registry_ = nullptr;	// レジストリ
};