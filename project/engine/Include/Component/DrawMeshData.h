#pragma once
#include <Vector4.h>
#include <RangeAllocator.h>
#include <d3d12.h>
#include <string>

/// @brief AABB用メッシュ情報
struct MeshInfoForAABB final {
	uint32_t vertexOffset = 0;	// 頂点オフセット
	uint32_t vertexCount = 0;	// 頂点数
	uint32_t aabbIndex = 0;		// AABBインデックス
};

/// @brief AABB用頂点データ
struct VertexDataForAABB final {
	Vector4 position;	// 位置
};

/// @brief 描画用メッシュデータ(GPU)
struct DrawMeshData final {
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView;	// 頂点バッファビュー
	D3D12_INDEX_BUFFER_VIEW indexBufferView;	// インデックスバッファビュー
	uint32_t indexCount = 0;					// インデックス数
};

class Registry;
class ModelManager;
class MeshManager;
struct GPUDataPools;

/// @brief 描画用メッシュデータシステム
class DrawMeshDataSystem final {
public:
	/// @brief コンストラクタ
	/// @param registry レジストリ
	/// @param modelManager モデルマネージャー
	/// @param meshManager メッシュマネージャー
	DrawMeshDataSystem(Registry *registry, ModelManager *modelManager, MeshManager *meshManager) : registry_(registry), modelManager_(modelManager), meshManager_(meshManager) {}

	/// @brief 描画用メッシュデータの転送
	/// @param gpuDataPools GPUデータプール群
	void TransferDrawMeshData(GPUDataPools &gpuDataPools);

	/// @brief AABB用メッシュ情報を生成
	/// @param vertexRange 頂点範囲
	/// @param aabbIndex AABBインデックス
	/// @return AABB用メッシュ情報
	MeshInfoForAABB MakeMeshInfoForAABB(Range vertexRange, uint32_t aabbIndex);

	/// @brief 描画用メッシュデータを作成
	/// @param meshName メッシュ名
	/// @return 描画用メッシュデータ
	DrawMeshData MakeDrawMeshData(const std::string &meshName);

	/// @brief AABB用の頂点データを生成
	std::vector<VertexDataForAABB> MakeVertexDataForAABB(const std::string &meshName);

private:
	Registry *registry_ = nullptr;	// レジストリ
	ModelManager *modelManager_ = nullptr;	// モデルマネージャー
	MeshManager *meshManager_ = nullptr;	// メッシュマネージャー
};