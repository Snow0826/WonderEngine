#pragma once
#include <d3d12.h>
#include <memory>

class Device;
class Resource;

/// @brief インデックスバッファ
class IndexBuffer final {
public:
	/// @brief デストラクタ
	~IndexBuffer();

	/// @brief 初期化
	/// @param device デバイス
	/// @param indices インデックス数
	void Initialize(Device *device, size_t indices);

	/// @brief インデックスバッファビューを取得する
	/// @return インデックスバッファビュー
	D3D12_INDEX_BUFFER_VIEW GetIndexBufferView() const { return indexBufferView_; }

	/// @brief インデックスデータを取得する
	/// @return インデックスデータ
	uint32_t *GetIndexData() const { return indexData_; }

	/// @brief インデックス数を取得する
	/// @return インデックス数
	uint32_t GetIndices() const { return static_cast<uint32_t>(indices_); }

private:
	std::unique_ptr<Resource> resource_ = nullptr;	// リソース
	D3D12_INDEX_BUFFER_VIEW indexBufferView_{};		// インデックスバッファビュー
	uint32_t *indexData_ = nullptr;					// インデックスデータ
	size_t indices_ = 0;							// インデックス数
};