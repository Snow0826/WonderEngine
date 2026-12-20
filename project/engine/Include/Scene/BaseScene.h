#pragma once
#include <Entity.h>
#include <array>
#include <memory>
#include <string>

/// @brief カメラの種類
enum class CameraType {
	kMainCamera,		// メインカメラ
	kDebugCamera,		// デバッグカメラ
	kCountOfCameraType	// カメラの種類の数
};

class SceneManager;
class SpriteManager;
class TextManager;
class FootprintManager;
class DebugRenderer;
class PrimitiveGenerator;
class TreeGenerator;
class EntityManager;
class Registry;
class ComponentInspectorRegistry;
class HierarchyWindow;
class InspectorWindow;
class SceneViewWindow;
class GameViewWindow;
class EntityNameInspector;
class BlendModeInspector;
class ModelInspector;
class PrimitiveInspector;
class SpriteInspector;
class ParticleGroupInspector;
class EmitterSphereInspector;
class FieldInspector;
class TransformInspector;
class UVTransformInspector;
class MaterialInspector;
class LeafInfoInspector;
class InstanceDataInspector;
class CameraInspector;
class DirectionalLightInspector;
class PointLightInspector;
class SpotLightInspector;
class RigidBodyInspector;
class SoftBodyInspector;
class TreeConfigInspector;
class FootprintInspector;
class AABBInspector;
class SphereInspector;
class PlaneInspector;
class OBBInspector;
class CapsuleInspector;
class TransformSystem;
class MaterialSystem;
class LeafInfoSystem;
class InstanceDataSystem;
class DrawMeshDataSystem;
class CullingObjectDataSystem;
class CameraSystem;
class PhysicalSystem;
class CollisionSystem;
class AnimationSystem;
class AABBRenderSystem;
class SphereRenderSystem;
class PlaneRenderSystem;
class OBBRenderSystem;
class CapsuleRenderSystem;
class FrustumRenderSystem;
class SkeletonRenderSystem;
class BitmapFont;
class Fade;
class Grid;
class DebugCamera;
struct SelectionContext;

/// @brief 基底シーン
class BaseScene {
public:
	/// @brief コンストラクタ
	BaseScene();

	/// @brief デストラクタ
	virtual ~BaseScene();

	/// @brief 初期化
	/// @param sceneManager シーンマネージャー
	void Initialize(SceneManager *sceneManager);

	/// @brief 更新
	/// @param deltaTime デルタタイム
	void Update(float deltaTime);

	/// @brief フレームの終了処理
	void EndFrame();

	/// @brief シーンの初期化処理(派生クラスで実装)
	virtual void OnInitialize() = 0;

	/// @brief シーンの更新処理(派生クラスで実装)
	/// @param deltaTime デルタタイム
	virtual void OnUpdate(float deltaTime) = 0;

	/// @brief シーンの物理更新後処理(派生クラスで実装)
	virtual void OnAfterPhysicalUpdate() {}

	/// @brief シーンのワールド変換後処理(派生クラスで実装)
	virtual void OnAfterTransform() {}

protected:
	/// @brief シーンマネージャーを取得する
	/// @return シーンマネージャー
	SceneManager *GetSceneManager() const { return sceneManager_; }

	/// @brief レジストリを取得する
	/// @return レジストリ
	Registry *GetRegistry() const { return registry_.get(); }

	/// @brief スプライトマネージャーを取得する
	/// @return スプライトマネージャー
	SpriteManager *GetSpriteManager() const { return spriteManager_.get(); }

	/// @brief テキストマネージャーを取得する
	/// @return テキストマネージャー
	TextManager *GetTextManager() const { return textManager_.get(); }

	/// @brief フットプリントマネージャーを取得する
	/// @return フットプリントマネージャー
	FootprintManager *GetFootprintManager() const { return footprintManager_.get(); }

	/// @brief 木の生成器を取得する
	/// @return 木の生成器
	TreeGenerator *GetTreeGenerator() const { return treeGenerator_.get(); }

	/// @brief エンティティマネージャーを取得する
	/// @return エンティティマネージャー
	EntityManager *GetEntityManager() const { return entityManager_.get(); }

	/// @brief デバッグカメラがアクティブかどうかを取得する
	/// @return デバッグカメラがアクティブな場合はtrueを返す
	bool IsDebugCameraActive() const { return isDebugCameraActive_; }

	/// @brief カメラエンティティを取得する
	/// @param cameraType カメラの種類
	/// @return カメラエンティティ
	Entity GetCameraEntity(CameraType cameraType) const { return cameraEntities_[static_cast<uint32_t>(cameraType)]; }

	/// @brief 平行光源エンティティを取得する
	/// @return 平行光源エンティティ
	Entity GetDirectionalLightEntity() const { return directionalLightEntity_; }

private:
	/// @brief ウィンドウ
	struct Windows final {
		std::unique_ptr<HierarchyWindow> hierarchyWindow;	// 階層ウィンドウ
		std::unique_ptr<InspectorWindow> inspectorWindow;	// インスペクタウィンドウ
		std::unique_ptr<SceneViewWindow> sceneViewWindow;	// シーンビューウィンドウ
		std::unique_ptr<GameViewWindow> gameViewWindow;		// ゲームビューウィンドウ
	};

	/// @brief インスペクター
	struct Inspectors final {
		std::unique_ptr<EntityNameInspector> entityNameInspector;				// エンティティ名インスペクター
		std::unique_ptr<BlendModeInspector> blendModeInspector;					// ブレンドモードインスペクター
		std::unique_ptr<ModelInspector> modelInspector;							// モデルインスペクター
		std::unique_ptr<PrimitiveInspector> primitiveInspector;					// プリミティブインスペクター
		std::unique_ptr<SpriteInspector> spriteInspector;						// スプライトインスペクター
		std::unique_ptr<ParticleGroupInspector> particleGroupInspector;			// パーティクルグループインスペクター
		std::unique_ptr<EmitterSphereInspector> emitterSphereInspector;			// 球状エミッターインスペクター
		std::unique_ptr<FieldInspector> fieldInspector;							// フィールドインスペクター
		std::unique_ptr<TransformInspector> transformInspector;					// 変換データインスペクター
		std::unique_ptr<UVTransformInspector> uvTransformInspector;				// UV変換データインスペクター
		std::unique_ptr<MaterialInspector> materialInspector;					// マテリアルインスペクター
		std::unique_ptr<LeafInfoInspector> leafInfoInspector;					// 葉情報インスペクター
		std::unique_ptr<InstanceDataInspector> instanceDataInspector;			// インスタンスデータインスペクター
		std::unique_ptr<CameraInspector> cameraInspector;						// カメラインスペクター
		std::unique_ptr<DirectionalLightInspector> directionalLightInspector;	// 平行光源インスペクター
		std::unique_ptr<PointLightInspector> pointLightInspector;				// 点光源インスペクター
		std::unique_ptr<SpotLightInspector> spotLightInspector;					// スポットライトインスペクター
		std::unique_ptr<RigidBodyInspector> rigidBodyInspector;					// 剛体インスペクター
		std::unique_ptr<SoftBodyInspector> softBodyInspector;					// ソフトボディインスペクター
		std::unique_ptr<TreeConfigInspector> treeConfigInspector;				// 木の設定インスペクター
		std::unique_ptr<FootprintInspector> footprintInspector;					// フットプリントインスペクター
		std::unique_ptr<AABBInspector> aabbInspector;							// AABBインスペクター
		std::unique_ptr<SphereInspector> sphereInspector;						// 球インスペクター
		std::unique_ptr<PlaneInspector> planeInspector;							// 平面インスペクター
		std::unique_ptr<OBBInspector> obbInspector;								// OBBインスペクター
		std::unique_ptr<CapsuleInspector> capsuleInspector;						// カプセルインスペクター
	};

	/// @brief システム
	struct Systems final {
		std::unique_ptr<TransformSystem> transformSystem;					// 変換システム
		std::unique_ptr<MaterialSystem> materialSystem;						// マテリアルシステム
		std::unique_ptr<LeafInfoSystem> leafInfoSystem;						// 葉情報システム
		std::unique_ptr<InstanceDataSystem> instanceDataSystem;				// インスタンスデータシステム
		std::unique_ptr<DrawMeshDataSystem> drawMeshDataSystem;				// 描画メッシュデータシステム
		std::unique_ptr<CullingObjectDataSystem> cullingObjectDataSystem;	// カリングオブジェクトデータシステム
		std::unique_ptr<CameraSystem> cameraSystem;							// カメラシステム
		std::unique_ptr<PhysicalSystem> physicalSystem;						// 物理システム
		std::unique_ptr<CollisionSystem> collisionSystem;					// 衝突システム
		std::unique_ptr<AnimationSystem> animationSystem;					// アニメーションシステム
		std::unique_ptr<AABBRenderSystem> aabbRenderSystem;					// AABBの描画システム
		std::unique_ptr<SphereRenderSystem> sphereRenderSystem;				// 球の描画システム
		std::unique_ptr<PlaneRenderSystem> planeRenderSystem;				// 平面の描画システム
		std::unique_ptr<OBBRenderSystem> obbRenderSystem;					// OBBの描画システム
		std::unique_ptr<CapsuleRenderSystem> capsuleRenderSystem;			// カプセルの描画システム
		std::unique_ptr<FrustumRenderSystem> frustumRenderSystem;			// 視錐台の描画システム
		std::unique_ptr<SkeletonRenderSystem> skeletonRenderSystem;			// スケルトンの描画システム
	};

	using CameraEntities = std::array<Entity, static_cast<uint32_t>(CameraType::kCountOfCameraType)>;
	SceneManager *sceneManager_ = nullptr;										// シーンマネージャー
	Windows windows_;															// ウィンドウ
	Inspectors inspectors_;														// インスペクター
	Systems systems_;															// システム
	std::unique_ptr<SpriteManager> spriteManager_;								// スプライトマネージャー
	std::unique_ptr<TextManager> textManager_;									// テキストマネージャー
	std::unique_ptr<FootprintManager> footprintManager_;						// フットプリントマネージャー
	std::unique_ptr<DebugRenderer> debugRenderer_;								// デバッグレンダラー
	std::unique_ptr<PrimitiveGenerator> primitiveGenerator_;					// プリミティブジェネレーター
	std::unique_ptr<TreeGenerator> treeGenerator_;								// 木の生成器
	std::unique_ptr<EntityManager> entityManager_;								// エンティティマネージャー
	std::unique_ptr<Registry> registry_;										// レジストリ
	std::unique_ptr<ComponentInspectorRegistry> componentInspectorRegistry_;	// コンポーネントインスペクターレジストリ
	std::unique_ptr<SelectionContext> selection_;								// 選択コンテキスト
	std::unique_ptr<BitmapFont> bitmapFont_;									// ビットマップフォント
	std::unique_ptr<Fade> fade_;												// フェード
	std::unique_ptr<Grid> grid_;												// グリッド
	std::unique_ptr<DebugCamera> debugCamera_;									// デバッグカメラ
	bool isDebugCameraActive_ = false;											// デバッグカメラの有効フラグ
	CameraEntities cameraEntities_{};											// カメラエンティティリスト
	Entity directionalLightEntity_ = 0;											// 平行光源のエンティティ

	/// @brief カメラエンティティを設定する
	/// @param cameraType カメラの種類
	/// @param entity カメラエンティティ
	void SetCameraEntity(CameraType cameraType, Entity entity) { cameraEntities_[static_cast<uint32_t>(cameraType)] = entity; }
};