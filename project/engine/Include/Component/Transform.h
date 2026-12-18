#pragma once
#include "Vector3.h"
#include "Quaternion.h"
#include "Matrix4x4.h"
#include <Entity.h>
#include <string>
#include <vector>

/// @brief 変換データ(CPU)が変更されたフラグ
struct DirtyTransform final {};

/// @brief 変換データ(GPU)が変更されたフラグ
struct DirtyTransformData final {};

/// @brief ビルボードを有効にするフラグ
struct EnableBillboard final {};

/// @brief オイラー角変換データ(CPU)
struct EulerTransform final {
	Vector3 scale = { 1.0f, 1.0f, 1.0f };		// スケール
	Vector3 rotate = { 0.0f, 0.0f, 0.0f };		// 回転
	Vector3 translate = { 0.0f, 0.0f, 0.0f };	// 平行移動
};

/// @brief クォータニオン変換データ(CPU)
struct QuaternionTransform final {
	Vector3 scale = { 1.0f, 1.0f, 1.0f };			// スケール
	Quaternion rotate = { 0.0f, 0.0f, 0.0f, 1.0f };	// 回転
	Vector3 translate = { 0.0f, 0.0f, 0.0f };		// 平行移動
};

/// @brief 共通変換データ(CPU)
struct CommonTransform final {
	Vector3 pivot = { 0.0f, 0.0f, 0.0f };		// ピボット
	Matrix4x4 rotateMatrix = MakeIdentity4x4();	// 回転行列
	Matrix4x4 worldMatrix = MakeIdentity4x4();	// ワールド行列
};

/// @brief 親子関係
struct Relationship final {
	Entity parent = std::numeric_limits<Entity>::max();	// 親エンティティ
	std::vector<Entity> children;	// 子エンティティ
};

/// @brief 変換データ(GPU)
struct TransformData final {
	Vector3 scale = { 1.0f, 1.0f, 1.0f };		// スケール
	Quaternion rotate = { 0.0f, 0.0f, 0.0f, 1.0f };	// 回転
	Vector3 translate = { 0.0f, 0.0f, 0.0f };	// 平行移動
	uint32_t enableBillboard = 0;	// ビルボードを有効にするか
};

/// @brief 変換データのハンドル
struct TransformHandle final {
	uint32_t value = 0;	// 値
};

class Registry;
template<typename T>
class GPUDataIndexPool;

/// @brief 変換システム
class TransformSystem final {
public:
	/// @brief コンストラクタ
	/// @param registry レジストリ
	TransformSystem(Registry *registry) : registry_(registry) {}

	/// @brief 更新
	void Update();

	/// @brief 変換データの転送
	/// @param pool 変換データプール
	void TransferTransformData(GPUDataIndexPool<TransformData> &pool);

	/// @brief 変換フラグの設定
	/// @param entity エンティティ
	void MarkDirty(Entity entity);

	/// @brief 変換行列の操作
	/// @param cameraView カメラのビュー行列
	/// @param cameraProjection カメラのプロジェクション行列
	/// @param matrix 編集する変換行列
	bool ManipulateTransform(float *cameraView, float *cameraProjection, float *matrix);

	/// @brief ローカル座標系の右方向ベクトルの取得
	/// @param entity エンティティ
	/// @return 右方向ベクトル
	Vector3 GetRight(Entity entity);

	/// @brief ローカル座標系の上方向ベクトルの取得
	/// @param entity エンティティ
	/// @return 上方向ベクトル
	Vector3 GetUp(Entity entity);

	/// @brief ローカル座標系の前方向ベクトルの取得
	/// @param entity エンティティ
	/// @return 前方向ベクトル
	Vector3 GetForward(Entity entity);

	/// @brief ワールド座標の取得
	/// @param entity エンティティ
	/// @return ワールド座標
	Vector3 GetWorldPosition(Entity entity);

	/// @brief オイラー角変換データ(CPU)から変換データ(GPU)への変換
	/// @param eulerTransform オイラー角変換データ(CPU)
	/// @param enableBillboard ビルボードを有効にするか
	/// @return 変換データ(GPU)
	static TransformData EulerTransformToTransformData(const EulerTransform &eulerTransform, bool enableBillboard = false);

	/// @brief クォータニオン変換データ(CPU)から変換データ(GPU)への変換
	/// @param quaternionTransform クォータニオン変換データ(CPU)
	/// @param enableBillboard ビルボードを有効にするか
	/// @return 変換データ(GPU)
	static TransformData QuaternionTransformToTransformData(const QuaternionTransform &quaternionTransform, bool enableBillboard = false);

private:
	Registry *registry_ = nullptr;

	/// @brief ワールド行列の更新
	/// @param entity エンティティ
	/// @param parentWorldMatrix 親のワールド行列
	void UpdateWorldMatrix(Entity entity, const Matrix4x4 &parentWorldMatrix);
};

/// @brief 変換データインスペクター
class TransformInspector {
public:
	/// @brief コンストラクタ
	/// @param registry レジストリ
	TransformInspector(Registry *registry) : registry_(registry) {}

	/// @brief オイラー角変換データインスペクターの描画
	/// @param entity エンティティ
	void DrawEulerTransform(Entity entity);

	/// @brief クォータニオン変換データインスペクターの描画
	/// @param entity エンティティ
	void DrawQuaternionTransform(Entity entity);

	/// @brief 共通変換データインスペクターの描画
	/// @param entity エンティティ
	void DrawCommonTransform(Entity entity);

private:
	Registry *registry_ = nullptr;	// レジストリ
};