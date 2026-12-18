#pragma once
#include "BaseScene.h"

class Player;
class CameraController;

/// @brief ゲームシーン
class GameScene : public BaseScene {
public:
	/// @brief コンストラクタ
	GameScene();

	/// @brief デストラクタ
	~GameScene() override;

	/// @brief 初期化
	void OnInitialize() override;

	/// @brief 更新
	/// @param deltaTime デルタタイム
	void OnUpdate(float deltaTime) override;

private:
	std::unique_ptr<Player> player_;	// プレイヤー
	std::unique_ptr<CameraController> cameraController_;	// カメラコントローラー
	const float kFieldWidth = 1024.0f;	// フィールドの幅
	const float kFieldHeight = 1024.0f;	// フィールドの高さ
	const float kMinIntervalRadius = 16.0f;	// サンプル間の最小間隔半径
};