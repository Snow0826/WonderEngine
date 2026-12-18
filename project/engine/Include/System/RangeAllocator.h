#pragma once
#include <cstdint>
#include <vector>
#include <limits>

/// @brief 範囲
struct Range final {
	uint32_t offset = std::numeric_limits<uint32_t>::max();	// オフセット 
	uint32_t count = 0;	// カウント

	bool IsValid() const {
		return offset != std::numeric_limits<uint32_t>::max() && count > 0;
	}
};

/// @brief 範囲アロケーター
class RangeAllocator final {
public:
	/// @brief コンストラクタ
	/// @param capacity アロケーターの容量
	explicit RangeAllocator(uint32_t capacity) : capacity_(capacity) {
		Clear();
	}

	/// @brief 範囲を割り当てる
	/// @param count 割り当てる範囲のカウント
	/// @return 割り当てられた範囲。割り当てに失敗した場合は、offsetがstd::numeric_limits<uint32_t>::max()のRangeを返す
	Range Allocate(uint32_t count);

	/// @brief 範囲を解放する
	/// @param range 解放する範囲
	void Free(Range range);

	/// @brief アロケーターをクリアする
	void Clear();

	/// @brief アロケーターの容量を取得する
	/// @return アロケーターの容量
	uint32_t GetCapacity() const;

private:
	uint32_t capacity_ = 0;	// アロケーターの容量
	std::vector<Range> freeRanges_;	// 空き範囲リスト
};
