#pragma once

class Registry;
class PrimitiveGenerator;
class InstanceAllocator;

/// @brief 地面のエンティティ作成クラス
class GroundFactory {
public:
	/// @brief 地面の作成
	/// @param registry レジストリ
	/// @param primitiveGenerator プリミティブジェネレータ
	/// @param instanceAllocator インスタンスアロケータ
	static void Create(Registry &registry, PrimitiveGenerator &primitiveGenerator, InstanceAllocator &instanceAllocator);
};