#pragma once
#include "Vector3.h"
#include "Matrix4x4.h"
#include <numbers>
#include <Entity.h>

/// @brief カメラ
struct Camera final {
	float fovY = std::numbers::pi_v<float> / 4.0f;	// 垂直方向の視野角（ラジアン）
	float aspectRatio = 16.0f / 9.0f;				// アスペクト比（横幅/縦幅）
	float nearZ = 0.1f;								// ニアクリップ面の距離
	float farZ = 1024.0f;							// ファークリップ面の距離
};

/// @brief レンダリングカメラ
struct RenderingCamera final {};

/// @brief メインカメラ
struct MainCamera final {};

/// @brief ビュー単位データ
struct PerViewData final {
	Matrix4x4 view = MakeIdentity4x4();			// ビュー行列
	Matrix4x4 projection = MakeIdentity4x4();	// 射影行列
	Matrix4x4 billboard = MakeIdentity4x4();	// ビルボード行列
};

/// @brief カメラ座標
struct CameraPosition final {
	Vector3 worldPosition;	// ワールド座標
};

struct CommonTransform;

/// @brief ビュー単位データの作成
/// @param camera カメラ
/// @param transform 共通変換データ(CPU)
/// @return ビュー単位データ
PerViewData MakePerView(const Camera &camera, const CommonTransform &transform);

class Registry;

/// @brief カメラシステム
class CameraSystem final {
public:
	/// @brief コンストラクタ
	/// @param registry レジストリ
	CameraSystem(Registry *registry) : registry_(registry) {}

	/// @brief レンダリングカメラの切り替え
	/// @param cameraEntity カメラエンティティ
	void SwitchRenderingCamera(Entity cameraEntity);

private:
	Registry *registry_ = nullptr;	// レジストリ
};

/// @brief カメラインスペクター
class CameraInspector final {
public:
	/// @brief コンストラクタ
	/// @param registry レジストリ
	CameraInspector(Registry *registry) : registry_(registry) {}

	/// @brief カメラインスペクターの描画
	/// @param entity エンティティ
	void Draw(Entity entity);

private:
	Registry *registry_ = nullptr;	// レジストリ
};