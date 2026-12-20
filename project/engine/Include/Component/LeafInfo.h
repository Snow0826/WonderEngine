#pragma once
#include <Vector2.h>
#include <Vector3.h>
#include <Entity.h>

/// @brief 葉情報(CPU)
struct LeafInfoForCPU final {
	float uvScaleX = 0.72f;							// UVスケールX
	Vector2 tipA = { 0.08f, 0.5f };					// 葉の先端Aの座標
	Vector2 tipB = { 0.92f, 0.5f };					// 葉の先端Bの座標
	Vector2 upperControlA = { 0.30f, 0.10f };		// 上側の制御点Aの座標
	Vector2 upperControlB = { 0.70f, 0.10f };		// 上側の制御点Bの座標
	Vector2 lowerControlA = { 0.30f, 0.90f };		// 下側の制御点Aの座標
	Vector2 lowerControlB = { 0.70f, 0.90f };		// 下側の制御点Bの座標
	Vector2 veinA = { 0.08f, 0.5f };				// 葉脈の始点Aの座標
	Vector2 veinB = { 0.92f, 0.5f };				// 葉脈の終点Bの座標
	Vector2 veinControlA = { 0.34f, 0.47f };		// 葉脈の制御点Aの座標
	Vector2 veinControlB = { 0.66f, 0.53f };		// 葉脈の制御点Bの座標
	float minVeinWidth = 0.003f;					// 葉脈幅（最小）
	float maxVeinWidth = 0.012f;					// 葉脈幅（最大）
	Vector3 leafColorA = { 0.1f, 0.42f, 0.12f };	// 葉色A
	Vector3 leafColorB = { 0.24f, 0.68f, 0.2f };	// 葉色B
	Vector3 veinColor = { 0.58f, 0.78f, 0.3f };		// 葉脈色
};

/// @brief 葉情報(GPU)
struct LeafInfoForGPU final {
	float uvScaleX = 0.72f;							// UVスケールX
	Vector2 tipA = { 0.08f, 0.5f };					// 葉の先端Aの座標
	Vector2 tipB = { 0.92f, 0.5f };					// 葉の先端Bの座標
	Vector2 upperControlA = { 0.30f, 0.10f };		// 上側の制御点Aの座標
	Vector2 upperControlB = { 0.70f, 0.10f };		// 上側の制御点Bの座標
	Vector2 lowerControlA = { 0.30f, 0.90f };		// 下側の制御点Aの座標
	Vector2 lowerControlB = { 0.70f, 0.90f };		// 下側の制御点Bの座標
	Vector2 veinA = { 0.08f, 0.5f };				// 葉脈の始点Aの座標
	Vector2 veinB = { 0.92f, 0.5f };				// 葉脈の終点Bの座標
	Vector2 veinControlA = { 0.34f, 0.47f };		// 葉脈の制御点Aの座標
	Vector2 veinControlB = { 0.66f, 0.53f };		// 葉脈の制御点Bの座標
	float minVeinWidth = 0.003f;					// 葉脈幅（最小）
	float maxVeinWidth = 0.012f;					// 葉脈幅（最大）
	Vector3 leafColorA = { 0.1f, 0.42f, 0.12f };	// 葉色A
	Vector3 leafColorB = { 0.24f, 0.68f, 0.2f };	// 葉色B
	Vector3 veinColor = { 0.58f, 0.78f, 0.3f };		// 葉脈色
};

class Registry;
template<typename T>
class GPUDataIndexPool;

/// @brief 葉情報システム
class LeafInfoSystem final {
public:
	/// @brief コンストラクタ
	/// @param registry レジストリ
	LeafInfoSystem(Registry *registry) : registry_(registry) {}

	/// @brief 葉情報の転送
	/// @param pool 葉情報プール
	void TransferLeafInfo(GPUDataIndexPool<LeafInfoForGPU> &pool);

	/// @brief 葉情報(CPU)から葉情報(GPU)への変換
	/// @param leafInfoForCPU 葉情報(CPU)
	/// @return 葉情報(GPU)
	static LeafInfoForGPU LeafInfoForCPUToLeafInfoForGPU(const LeafInfoForCPU &leafInfoForCPU);

private:
	Registry *registry_ = nullptr;	// レジストリ
};

/// @brief 葉情報インスペクター
class LeafInfoInspector final {
public:
	/// @brief コンストラクタ
	/// @param registry レジストリ
	LeafInfoInspector(Registry *registry) : registry_(registry) {}

	/// @brief 葉情報インスペクターの描画
	/// @param entity エンティティ
	void Draw(Entity entity);

private:
	Registry *registry_ = nullptr;	// レジストリ
};