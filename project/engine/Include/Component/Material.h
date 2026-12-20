#pragma once
#include "Vector3.h"
#include "Vector4.h"
#include "Matrix4x4.h"
#include <Entity.h>

/// @brief マテリアル(CPU)
struct MaterialForCPU final {
	Vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };	// 色
	uint32_t textureHandle = 0;					// テクスチャハンドル
	uint32_t enableLighting = 1;				// ライティングの有効化
	uint32_t enableFlipV = 0;					// V座標を反転するか
	uint32_t enableMipmaps = 1;					// ミップマップ有効フラグ
	float shininess = 32.0f;					// 光沢度
	Vector3 specular = { 1.0f, 1.0f, 1.0f };	// スペキュラカラー
	float environmentCoefficient = 1.0f;		// 環境光の影響度
};

/// @brief マテリアル(GPU)
struct MaterialForGPU final {
	Vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };			// 色
	uint32_t textureHandle = 0;							// テクスチャハンドル
	uint32_t enableLighting = 1;						// ライティングの有効化
	uint32_t enableFlipV = 0;							// V座標を反転するか
	uint32_t enableMipmaps = 1;							// ミップマップ有効フラグ
	Matrix4x4 uvTransformMatrix = MakeIdentity4x4();	// UV変換行列
	float shininess = 32.0f;							// 光沢度
	Vector3 specular = { 1.0f, 1.0f, 1.0f };			// スペキュラカラー
	float environmentCoefficient = 1.0f;				// 環境光の影響度
};

class Registry;
template<typename T>
class GPUDataIndexPool;

/// @brief マテリアルシステム
class MaterialSystem final {
public:
	/// @brief コンストラクタ
	/// @param registry レジストリ
	MaterialSystem(Registry *registry) : registry_(registry) {}

	/// @brief マテリアルデータの転送
	/// @param pool マテリアルデータプール
	void TransferMaterial(GPUDataIndexPool<MaterialForGPU> &pool);

	/// @brief マテリアル(CPU)からマテリアル(GPU)への変換
	/// @param materialForCPU マテリアル(CPU)
	/// @return マテリアル(GPU)
	static MaterialForGPU MaterialForCPUToMaterialForGPU(const MaterialForCPU &materialForCPU);

private:
	Registry *registry_ = nullptr;	// レジストリ
};

/// @brief マテリアルインスペクター
class MaterialInspector final {
public:
	/// @brief コンストラクタ
	/// @param registry レジストリ
	MaterialInspector(Registry *registry) : registry_(registry) {}

	/// @brief マテリアルインスペクターの描画
	/// @param entity エンティティ
	void Draw(Entity entity);

private:
	Registry *registry_ = nullptr;	// レジストリ
};