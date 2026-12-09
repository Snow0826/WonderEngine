#pragma once

class Registry;
class PrimitiveGenerator;
class TextureManager;
struct GPUDataPools;

/// @brief 地面のエンティティ作成クラス
class GroundFactory {
public:
	/// @brief 地面の作成
	/// @param registry レジストリ
	/// @param primitiveGenerator プリミティブジェネレータ
	/// @param textureManager テクスチャマネージャ
	/// @param gpuDataPools GPUデータプール
	static void Create(Registry &registry, PrimitiveGenerator &primitiveGenerator, const TextureManager &textureManager, GPUDataPools &gpuDataPools);
};