#pragma once

class Registry;
class PrimitiveGenerator;
class ModelManager;
class TextureManager;
class MeshManager;
struct GPUDataPools;

/// @brief 地面のエンティティ作成クラス
class GroundFactory {
public:
	/// @brief 地面の作成
	/// @param registry レジストリ
	/// @param primitiveGenerator プリミティブジェネレータ
	/// @param modelManager モデルマネージャ
	/// @param textureManager テクスチャマネージャ
	/// @param meshManager メッシュマネージャ
	/// @param gpuDataPools GPUデータプール
	static void Create(Registry &registry, PrimitiveGenerator &primitiveGenerator, ModelManager &modelManager, TextureManager &textureManager, MeshManager &meshManager, GPUDataPools &gpuDataPools);
};