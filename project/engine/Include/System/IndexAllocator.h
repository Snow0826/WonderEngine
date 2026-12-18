#pragma once
#include <cstdint>
#include <vector>
#include <limits>

/// @brief インデックス
/// @tparam T インデックスの型
template<typename T>
struct Index final {
	uint32_t value = std::numeric_limits<uint32_t>::max();
};

/// @brief インデックスアロケーター
/// @tparam T インデックスの型
template<typename T>
class IndexAllocator final {
public:
	/// @brief コンストラクタ
	/// @param capacity アロケーターの容量
	explicit IndexAllocator(uint32_t capacity) : capacity_(capacity) {
		freeIndices_.reserve(capacity);
		for (uint32_t i = capacity; i > 0; --i) {
			freeIndices_.emplace_back(Index<T>{ i - 1 });
		}
	}

	/// @brief インデックスを割り当てる
	/// @return 割り当てられたインデックス。割り当てに失敗した場合は、valueがstd::numeric_limits<uint32_t>::max()のIndex<T>を返す
	Index<T> Allocate() {
		if (freeIndices_.empty()) {
			return {};
		}
		Index<T> index = freeIndices_.back();
		freeIndices_.pop_back();
		return index;
	}

	/// @brief インデックスを解放する
	/// @param index 解放するインデックス
	void Free(Index<T> index) {
		if (index.value == std::numeric_limits<uint32_t>::max()) {
			return;
		}
		freeIndices_.emplace_back(index);
	}

	/// @brief アロケーターをクリアする
	void Clear() {
		freeIndices_.clear();
		for (uint32_t i = capacity_; i > 0; --i) {
			freeIndices_.emplace_back(Index<T>{ i - 1 });
		}
	}

	/// @brief アロケーターの容量を取得する
	/// @return アロケーターの容量
	uint32_t GetCapacity() const {
		return capacity_;
	}

private:
	uint32_t capacity_ = 0;
	std::vector<Index<T>> freeIndices_;	// フリーインデックス
};
