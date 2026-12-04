#pragma once
#include "BaseScene.h"

class Player;
class CameraController;

/// @brief テストシーン
class TestScene : public BaseScene {
public:
	/// @brief コンストラクタ
	TestScene();

	/// @brief デストラクタ
	~TestScene() override;

	/// @brief 初期化
	void OnInitialize() override;

	/// @brief 更新
	/// @param deltaTime デルタタイム
	void OnUpdate(float deltaTime) override;

private:
	std::unique_ptr<Player> player_;		// プレイヤー
	std::unique_ptr<CameraController> cameraController_;	// カメラコントローラー
	const float kFieldWidth = 512.0f;	// フィールドの幅
	const float kFieldHeight = 512.0f;	// フィールドの高さ
	const float kMinIntervalRadius = 16.0f;	// サンプル間の最小間隔半径
};