#pragma once
#include <RangeAllocator.h>
#include <Device.h>
#include <Resource.h>
#include <Logger.h>
#include <span>
#include <algorithm>

/// @brief GPUデータ範囲プール
/// @tparam T GPUデータの型
template <typename T>
class GPUDataRangePool final {
public:
	/// @brief コンストラクタ
	/// @param device デバイス
	/// @param capacity プールの容量
	/// @param name プールの名前
	/// @param logStream ログストリーム
	explicit GPUDataRangePool(Device *device, uint32_t capacity, const std::string &name, std::ofstream &logStream)
		: rangeAllocator_(std::make_unique<RangeAllocator>(capacity)) {
		DescriptorHeap *gpuCbvSrvUavDescriptorHeap = device->GetGpuCbvSrvUavDescriptorHeap();

		// StructuredBufferの作成
		resource_ = Resource::CreateUploadBuffer(device, sizeof(T) * capacity);
		resource_->SetName(name);
		resource_->Map(reinterpret_cast<void **>(&mappedData_));
		srvHandle_ = gpuCbvSrvUavDescriptorHeap->AllocateDescriptor();

		// SRVの作成
		D3D12_SHADER_RESOURCE_VIEW_DESC srvBufferDesc{};
		srvBufferDesc.Format = DXGI_FORMAT_UNKNOWN;											// バッファなのでフォーマットなし
		srvBufferDesc.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;							// バッファビュー
		srvBufferDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;	// 標準設定
		srvBufferDesc.Buffer.FirstElement = 0;												// 先頭の要素
		srvBufferDesc.Buffer.NumElements = capacity;										// 要素数
		srvBufferDesc.Buffer.StructureByteStride = sizeof(T);								// 構造体のサイズ
		srvBufferDesc.Buffer.Flags = D3D12_BUFFER_SRV_FLAG_NONE;							// 特になし
		gpuCbvSrvUavDescriptorHeap->CreateShaderResourceView(resource_->GetResource(), srvBufferDesc, srvHandle_);
		Logger::Log(logStream, name + " SRVDescriptorIndex: " + std::to_string(srvHandle_) + "\n");
	}

	/// @brief GPUデータを確保する
	/// @param data 確保するデータ
	/// @return 割り当てられた範囲。割り当てに失敗した場合は、offsetがstd::numeric_limits<uint32_t>::max()のRangeを返す
	Range Allocator(std::span<const T> data) {
		if (data.empty() || data.size() > std::numeric_limits<uint32_t>::max()) {
			return {};
		}

		Range range = rangeAllocator_->Allocate(static_cast<uint32_t>(data.size()));
		if (!range.IsValid()) {
			return {};
		}

		count_ += range.count;
		std::copy(data.begin(), data.end(), mappedData_ + range.offset);
		return range;
	}

	/// @brief GPUデータを更新する
	/// @param range 更新するデータの範囲
	/// @param data 更新するデータ
	void Update(Range range, std::span<const T> data) {
		if (!range.IsValid() || data.size() != range.count) {
			return;
		}

		const uint32_t capacity = rangeAllocator_->GetCapacity();
		if (range.offset > capacity || range.count > capacity - range.offset) {
			return;
		}

		std::copy(data.begin(), data.end(), mappedData_ + range.offset);
	}

	/// @brief GPUデータを解放する	
	/// @param range 解放するデータの範囲
	void Free(Range range) {
		if (!range.IsValid()) {
			return;
		}

		const uint32_t capacity = rangeAllocator_->GetCapacity();
		if (range.offset > capacity || range.count > capacity - range.offset) {
			return;
		}

		count_ -= range.count;
		std::fill_n(mappedData_ + range.offset, range.count, T{});
		rangeAllocator_->Free(range);
	}

	/// @brief GPUデータをクリアする
	void Clear() {
		rangeAllocator_->Clear();
		std::memset(mappedData_, 0, sizeof(T) * rangeAllocator_->GetCapacity());
		count_ = 0;
	}

	/// @brief 現在のデータ数を取得する
	/// @return 現在のデータ数
	uint32_t GetCount() const {
		return count_;
	}

	/// @brief SRVハンドルを取得する
	/// @return SRVハンドル
	uint32_t GetSrvHandle() const {
		return srvHandle_;
	}

private:
	std::unique_ptr<RangeAllocator> rangeAllocator_;	// 範囲アロケーター
	std::unique_ptr<Resource> resource_;	// リソース
	T *mappedData_ = nullptr;	// マッピングされたデータ
	uint32_t count_ = 0;		// 現在のデータ数
	uint32_t srvHandle_ = 0;	// SRVハンドル
};
