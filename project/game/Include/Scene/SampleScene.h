#pragma once
#include "BaseScene.h"
#include <queue>

/// @brief サンプルシーン
class SampleScene : public BaseScene {
public:
	/// @brief デストラクタ
	~SampleScene() override = default;

	/// @brief 初期化
	void OnInitialize() override;

	/// @brief 更新
	/// @param deltaTime デルタタイム
	void OnUpdate(float deltaTime) override;
};