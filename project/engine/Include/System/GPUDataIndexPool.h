#pragma once
#include <GPUDataRangePool.h>
#include <IndexAllocator.h>

/// @brief GPUデータインデックスプール
template<typename T>
class GPUDataIndexPool final {
public:
	/// @brief コンストラクタ
	/// @param device デバイス
	/// @param capacity プールの容量
	/// @param name プールの名前
	/// @param logStream ログストリーム
	explicit GPUDataIndexPool(Device *device, uint32_t capacity, const std::string &name, std::ofstream &logStream)
		: indexAllocator_(std::make_unique<IndexAllocator<T>>(capacity)) {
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
	/// @return 割り当てられたインデックス。割り当てに失敗した場合は、valueがstd::numeric_limits<uint32_t>::max()のIndex<T>を返す
	Index<T> Allocator(const T &data) {
		Index<T> index = indexAllocator_->Allocate();
		if (index.value == std::numeric_limits<uint32_t>::max()) {
			return {};
		}

		mappedData_[index.value] = data;
		count_++;
		return index;
	}

	/// @brief GPUデータを更新する
	/// @param index 更新するデータのインデックス
	/// @param data 更新するデータ
	void Update(Index<T> index, const T &data) {
		if (index.value == std::numeric_limits<uint32_t>::max()) {
			return;
		}

		mappedData_[index.value] = data;
	}

	/// @brief GPUデータを解放する
	/// @param index 解放するデータのインデックス
	void Free(Index<T> index) {
		if (index.value == std::numeric_limits<uint32_t>::max()) {
			return;
		}

		count_--;
		mappedData_[index.value] = {};
		indexAllocator_->Free(index);
	}

	/// @brief GPUデータをクリアする
	void Clear() {
		indexAllocator_->Clear();
		std::memset(mappedData_, 0, sizeof(T) * indexAllocator_->GetCapacity());
		count_ = 0;
	}

	/// @brief GPUデータを取得する
	/// @param index 取得するデータのインデックス
	/// @return 取得したデータ
	const T &GetData(Index<T> index) const {
		return mappedData_[index.value];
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
	std::unique_ptr<IndexAllocator<T>> indexAllocator_;	// インデックスアロケーター
	std::unique_ptr<Resource> resource_;	// リソース
	T *mappedData_ = nullptr;	// マッピングされたデータ
	uint32_t count_ = 0;		// 現在のデータ数
	uint32_t srvHandle_ = 0;	// SRVハンドル
};

struct TransformData;
struct MaterialForGPU;
struct LeafInfoForGPU;
struct InstanceDataForGPU;
struct MeshInfoForAABB;
struct DrawMeshData;
struct CullingObjectData;
struct VertexDataForAABB;

/// @brief GPUデータプール群
struct GPUDataPools final {
	std::unique_ptr<GPUDataIndexPool<TransformData>> transformDataPool;			// 変換データプール
	std::unique_ptr<GPUDataIndexPool<MaterialForGPU>> materialPool;				// マテリアルプール
	std::unique_ptr<GPUDataIndexPool<LeafInfoForGPU>> leafInfoPool;				// 葉情報プール
	std::unique_ptr<GPUDataIndexPool<InstanceDataForGPU>> instanceDataPool;		// インスタンスデータプール
	std::unique_ptr<GPUDataIndexPool<MeshInfoForAABB>> meshInfoForAABBPool;		// AABB用メッシュ情報プール
	std::unique_ptr<GPUDataIndexPool<DrawMeshData>> drawMeshDataPool;			// 描画用メッシュデータプール
	std::unique_ptr<GPUDataIndexPool<CullingObjectData>> cullingObjectDataPool;	// カリングオブジェクトデータプール
	std::unique_ptr<GPUDataRangePool<VertexDataForAABB>> vertexDataForAABBPool;	// AABB用頂点データプール
};