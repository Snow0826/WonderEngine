#pragma once
#include <Vector3.h>
#include <Entity.h>

class Registry;
class Input;

/// @brief カメラコントローラー
class CameraController {
public:
	/// @brief コンストラクタ
	/// @param registry レジストリ
	/// @param input インプット
	CameraController(Registry *registry, Input *input) : registry_(registry), input_(input) {}

	/// @brief 初期化
	/// @param cameraEntity カメラエンティティ
	/// @param targetEntity カメラの対象エンティティ
	void Initialize(Entity cameraEntity, Entity targetEntity);

	/// @brief 更新
	void Update();

private:
	Registry *registry_ = nullptr;	// レジストリ
	Input *input_ = nullptr;		// インプット
	Entity cameraEntity_ = 0;		// カメラエンティティ
	Entity targetEntity_ = 0;		// カメラの対象エンティティ
	Vector3 sphericalPosition_;		// カメラの球面座標
	Vector3 targetPosition_;        // カメラの対象位置
};