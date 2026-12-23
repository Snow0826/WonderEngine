#include "Texture.h"
#include "Resource.h"
#include "StringConverter.h"
#include "Logger.h"
#include "Device.h"
#include "d3dx12.h"
#include "CPUTimer.h"

#ifdef USE_IMGUI
#include <imgui.h>
#endif // USE_IMGUI

TextureManager::TextureManager(Device *device, std::ofstream *logStream) : device_(device), logStream_(logStream) {
	// DescriptorHeapを設定する
	DescriptorHeap *gpuCbvSrvUavDescriptorHeap = device_->GetGpuCbvSrvUavDescriptorHeap();
	ID3D12GraphicsCommandList *commandList = device_->GetCommandList();
	ID3D12DescriptorHeap *descriptorHeaps[] = { gpuCbvSrvUavDescriptorHeap->GetDescriptorHeap() };
	commandList->SetDescriptorHeaps(1, descriptorHeaps);
}

TextureManager::~TextureManager() = default;

void TextureManager::LoadTexture(const std::string &fileName) {
	CPUTimer timer;
	timer.Begin();

	// すでに読み込まれている場合は何もしない
	if (textures_.contains(fileName)) {
		timer.End();
		Logger::Log(*logStream_, "Texture already loaded: " + fileName + " in " + std::to_string(timer.GetMs()) + " ms\n");
		return;
	}

	// ファイル名が空の場合は白テクスチャを返す
	if (fileName.empty()) {
		timer.End();
		Logger::Log(*logStream_, "Error: Texture file name is empty. in " + std::to_string(timer.GetMs()) + " ms\n");
		return;
	}

	// Textureを読み込む
	auto texture = std::make_unique<Texture>();
	mipImages_ = LoadTexture("resources/texture", fileName);
	const DirectX::TexMetadata &metadata = mipImages_.GetMetadata();
	texture->resource = Resource::CreateTexture(device_, metadata);
	std::vector<D3D12_SUBRESOURCE_DATA> subResources;
	DirectX::PrepareUpload(device_->GetDevice(), mipImages_.GetImages(), mipImages_.GetImageCount(), metadata, subResources);
	uint64_t intermediateSize = GetRequiredIntermediateSize(texture->resource->GetResource(), 0, static_cast<UINT>(subResources.size()));
	texture->intermediateResource = Resource::CreateUploadBuffer(device_, intermediateSize);
	UpdateSubresources(device_->GetCommandList(), texture->resource->GetResource(), texture->intermediateResource->GetResource(), 0, 0, static_cast<UINT>(subResources.size()), subResources.data());

	// TransitionBarrierの設定(CopyDest->GenericRead)
	texture->resource->TransitionBarrier(D3D12_RESOURCE_STATE_GENERIC_READ);

	// SRVの設定
	D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
	srvDesc.Format = metadata.format;											// フォーマット
	srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;	// シェーダーのコンポーネントマッピング
	if (metadata.IsCubemap()) {
		srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURECUBE;	// キューブマップ
		srvDesc.TextureCube.MostDetailedMip = 0;					// 最も詳細なミップレベル
		srvDesc.TextureCube.MipLevels = UINT_MAX;					// ミップレベル数
		srvDesc.TextureCube.ResourceMinLODClamp = 0.0f;				// 最小LODクランプ
	} else {
		srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;					// テクスチャ2D
		srvDesc.Texture2D.MostDetailedMip = 0;									// 最も詳細なミップレベル
		srvDesc.Texture2D.MipLevels = static_cast<UINT>(metadata.mipLevels);	// ミップレベル数
		srvDesc.Texture2D.PlaneSlice = 0;										// プレーンスライス
	}

	// SRVの作成
	DescriptorHeap *gpuCbvSrvUavDescriptorHeap = device_->GetGpuCbvSrvUavDescriptorHeap();
	texture->readHandle = gpuCbvSrvUavDescriptorHeap->AllocateDescriptor();
	gpuCbvSrvUavDescriptorHeap->CreateShaderResourceView(texture->resource->GetResource(), srvDesc, texture->readHandle);
	Logger::Log(*logStream_, "Created SRV for texture: " + std::to_string(texture->readHandle) + "\n");

	if (Resource::IsUAVCompatible(device_->GetDevice(), metadata.format)) {
		// UAVの設定
		D3D12_UNORDERED_ACCESS_VIEW_DESC uavDesc{};
		uavDesc.Format = metadata.format;						// フォーマット
		uavDesc.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2D;	// テクスチャ2D
		uavDesc.Texture2D.MipSlice = 0;							// ミップスライス
		uavDesc.Texture2D.PlaneSlice = 0;						// プレーンスライス

		// UAVの作成
		DescriptorHeap *cpuCbvSrvUavDescriptorHeap = device_->GetCpuCbvSrvUavDescriptorHeap();
		texture->writeHandle = gpuCbvSrvUavDescriptorHeap->AllocateDescriptor();
		gpuCbvSrvUavDescriptorHeap->CreateUnorderedAccessView(texture->resource->GetResource(), uavDesc, texture->writeHandle);
		cpuCbvSrvUavDescriptorHeap->CreateUnorderedAccessView(texture->resource->GetResource(), uavDesc, texture->writeHandle);
		Logger::Log(*logStream_, "Created UAV for texture: " + std::to_string(texture->writeHandle) + "\n");
	} else {
		Logger::Log(*logStream_, "Warning: Texture format " + std::to_string(metadata.format) + " may not support UAV.\n");
	}

	// テクスチャリストに追加
	textures_.emplace(fileName, std::move(texture));
	timer.End();
	Logger::Log(*logStream_, "Loaded texture: " + fileName + " in " + std::to_string(timer.GetMs()) + " ms\n");
}

void TextureManager::CreateTexture(const std::string &name, float width, float height, const Vector4 &color) {
	CPUTimer timer;
	timer.Begin();

	if (name.empty() || textures_.contains(name)) {
		timer.End();
		Logger::Log(*logStream_, "Error: Texture name is empty or already exists: " + name + " in " + std::to_string(timer.GetMs()) + " ms\n");
		return;
	}

	constexpr DXGI_FORMAT kFormat = DXGI_FORMAT_R8G8B8A8_UNORM;

	if (width < 1 || height < 1 ||
		width > D3D12_REQ_TEXTURE2D_U_OR_V_DIMENSION ||
		height > D3D12_REQ_TEXTURE2D_U_OR_V_DIMENSION ||
		!Resource::IsUAVCompatible(device_->GetDevice(), kFormat)) {
		timer.End();
		Logger::Log(*logStream_, "Error: Invalid texture dimensions or format not UAV compatible: " + name + " in " + std::to_string(timer.GetMs()) + " ms\n");
		return;
	}

	auto texture = std::make_unique<Texture>();

	// テクスチャリソースの作成
	texture->resource = Resource::CreateTexture2D(
		device_,
		static_cast<size_t>(width),
		static_cast<size_t>(height),
		1,
		D3D12_RESOURCE_STATE_UNORDERED_ACCESS,
		kFormat,
		D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS,
		nullptr);

	// SRVの設定
	D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
	srvDesc.Format = kFormat;													// フォーマット
	srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;	// シェーダーのコンポーネントマッピング
	srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;						// テクスチャ2D
	srvDesc.Texture2D.MostDetailedMip = 0;										// 最も詳細なミップレベル
	srvDesc.Texture2D.MipLevels = 1;											// ミップレベル数
	srvDesc.Texture2D.PlaneSlice = 0;											// プレーンスライス

	// SRVの作成
	DescriptorHeap *gpuCbvSrvUavDescriptorHeap = device_->GetGpuCbvSrvUavDescriptorHeap();
	texture->readHandle = gpuCbvSrvUavDescriptorHeap->AllocateDescriptor();
	gpuCbvSrvUavDescriptorHeap->CreateShaderResourceView(texture->resource->GetResource(), srvDesc, texture->readHandle);
	Logger::Log(*logStream_, "Created SRV for texture: " + std::to_string(texture->readHandle) + "\n");

	// UAVの設定
	D3D12_UNORDERED_ACCESS_VIEW_DESC uavDesc{};
	uavDesc.Format = kFormat;								// フォーマット
	uavDesc.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2D;	// テクスチャ2D
	uavDesc.Texture2D.MipSlice = 0;							// ミップスライス
	uavDesc.Texture2D.PlaneSlice = 0;						// プレーンスライス

	// UAVの作成
	DescriptorHeap *cpuCbvSrvUavDescriptorHeap = device_->GetCpuCbvSrvUavDescriptorHeap();
	texture->writeHandle = gpuCbvSrvUavDescriptorHeap->AllocateDescriptor();
	gpuCbvSrvUavDescriptorHeap->CreateUnorderedAccessView(texture->resource->GetResource(), uavDesc, texture->writeHandle);
	cpuCbvSrvUavDescriptorHeap->CreateUnorderedAccessView(texture->resource->GetResource(), uavDesc, texture->writeHandle);
	Logger::Log(*logStream_, "Created UAV for texture: " + std::to_string(texture->writeHandle) + "\n");

	// RGBAで初期化
	const float clearColor[4] = {
		color.x, color.y, color.z, color.w
	};

	device_->GetCommandList()->ClearUnorderedAccessViewFloat(
		gpuCbvSrvUavDescriptorHeap->GetGPUDescriptorHandle(texture->writeHandle),
		cpuCbvSrvUavDescriptorHeap->GetCPUDescriptorHandle(texture->writeHandle),
		texture->resource->GetResource(),
		clearColor,
		0,
		nullptr
	);

	textures_.emplace(name, std::move(texture));
	timer.End();
	Logger::Log(*logStream_, "Loaded texture: " + name + " in " + std::to_string(timer.GetMs()) + " ms\n");
}

uint32_t TextureManager::GetTextureReadHandle(const std::string &fileName) const {
	if (textures_.contains(fileName)) {
		return textures_.at(fileName)->readHandle;
	}
	return textures_.at("white8x8.png")->readHandle;
}

uint32_t TextureManager::GetTextureWriteHandle(const std::string &fileName) const {
	if (textures_.contains(fileName)) {
		return textures_.at(fileName)->writeHandle;
	}
	return textures_.at("white8x8.png")->writeHandle;
}

uint32_t TextureManager::EditTexture([[maybe_unused]] const std::string &label, [[maybe_unused]] std::string &fileName) {
#ifdef USE_IMGUI
	if (ImGui::BeginCombo(label.c_str(), fileName.c_str())) {
		for (auto &texture : textures_) {
			bool selected = (texture.first == fileName);
			if (ImGui::Selectable(texture.first.c_str(), selected)) {
				fileName = texture.first;
			}
			if (selected) {
				ImGui::SetItemDefaultFocus();
			}
		}
		ImGui::EndCombo();
	}
#endif // USE_IMGUI
	return GetTextureReadHandle(fileName);
}

D3D12_RESOURCE_DESC TextureManager::GetResourceDesc(const std::string &fileName) const {
	assert(textures_.contains(fileName));
	return textures_.at(fileName)->resource->GetResource()->GetDesc();
}

Resource *TextureManager::GetTextureResource(const std::string &fileName) const {
	assert(textures_.contains(fileName));
	return textures_.at(fileName)->resource.get();
}

DirectX::ScratchImage TextureManager::LoadTexture(const std::string &directoryPath, const std::string &fileName) {
	// テクスチャの読み込み
	DirectX::ScratchImage image{};
	std::wstring filePathW = StringConverter::ConvertString(directoryPath + "/" + fileName);
	HRESULT hr;
	if (filePathW.ends_with(L".dds")) {
		hr = DirectX::LoadFromDDSFile(filePathW.c_str(), DirectX::DDS_FLAGS_NONE, nullptr, image);
		assert(SUCCEEDED(hr));
	} else {
		hr = DirectX::LoadFromWICFile(filePathW.c_str(), DirectX::WIC_FLAGS_FORCE_SRGB, nullptr, image);
		assert(SUCCEEDED(hr));
	}

	// ミップマップの作成
	DirectX::ScratchImage mipImages{};
	if (DirectX::IsCompressed(image.GetMetadata().format)) {
		mipImages = std::move(image);
	} else {
		hr = DirectX::GenerateMipMaps(image.GetImages(), image.GetImageCount(), image.GetMetadata(), DirectX::TEX_FILTER_SRGB, 4, mipImages);
		assert(SUCCEEDED(hr));
	}

	// ミップマップ付きのデータを返す
	return mipImages;
}