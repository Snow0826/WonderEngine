#pragma once
#include "BaseScene.h"

/// @brief サンプルシーン
class SampleScene : public BaseScene {
public:
	/// @brief コンストラクタ
	SampleScene();

	/// @brief デストラクタ
	~SampleScene() override;

	/// @brief 初期化
	void OnInitialize() override;

	/// @brief 更新
	/// @param deltaTime デルタタイム
	void OnUpdate(float deltaTime) override;

private:
	std::unique_ptr<DebugCamera> debugCamera_;	// デバッグカメラ
	const float kFieldWidth = 1024.0f;	// フィールドの幅
	const float kFieldHeight = 1024.0f;	// フィールドの高さ
	const float kMinIntervalRadius = 16.0f;	// サンプル間の最小間隔半径
};