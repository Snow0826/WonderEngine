#include "SampleScene.h"
#include "TestScene.h"
#include "GameScene.h"
#include "SceneManager.h"
#include "Input.h"
#include "Skybox.h"
#include "SkyboxFactory.h"

void SampleScene::OnInitialize() {
	SceneManager *sceneManager = GetSceneManager();
	Registry *registry = GetRegistry();
	MeshManager *meshManager = sceneManager->GetMeshManager();
	TextureManager *textureManager = sceneManager->GetTextureManager();
	SkyboxGenerator skyboxGenerator{ meshManager, textureManager };

	// スカイボックスエンティティの作成
	SkyboxFactory::Create(*registry, skyboxGenerator);
}

void SampleScene::OnUpdate(float deltaTime) {
	SceneManager *sceneManager = GetSceneManager();
	Input *input = sceneManager->GetInput();

	// テストシーンへの切り替え
	if (input->IsPressKey(DIK_1)) {
		sceneManager->SetNextScene(new TestScene());
	}

	// サンプルシーンへの切り替え
	if (input->IsPressKey(DIK_2)) {
		sceneManager->SetNextScene(new SampleScene());
	}

	// ゲームシーンへの切り替え
	if (input->IsPressKey(DIK_3)) {
		sceneManager->SetNextScene(new GameScene());
	}
}