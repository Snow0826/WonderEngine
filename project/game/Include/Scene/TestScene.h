#pragma once
#include "BaseScene.h"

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
	std::unique_ptr<DebugCamera> debugCamera_;	// デバッグカメラ
	const float kMinIntervalRadius = 32.0f;	// サンプル間の最小間隔半径
};