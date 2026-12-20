#include "Renderer.h"
#include "DebugRenderer.h"
#include "FullScreenEffect.h"
#include "GrayscaleEffect.h"
#include "VignetteEffect.h"
#include "BoxFilterEffect.h"
#include "GaussianFilterEffect.h"
#include "LuminanceBasedOutlineEffect.h"
#include "DepthBasedOutlineEffect.h"
#include "RadialBlurEffect.h"
#include "DissolveEffect.h"
#include "NoiseEffect.h"
#include "World.h"
#include "GPUDataIndexPool.h"
#include "Device.h"
#include "Resource.h"
#include "PipelineState.h"
#include "Texture.h"
#include "SkinCluster.h"
#include "Model.h"
#include "Primitive.h"
#include "Sprite.h"
#include "Particle.h"
#include "Camera.h"
#include "DirectionalLight.h"
#include "Skybox.h"
#include "SoftBody.h"
#include "FootprintMap.h"
#include "EntityComponentSystem.h"
#include "SelectionContext.h"
#include "ConstantBuffer.h"
#include "Footprint.h"
#include "ImGuiManager.h"
#include "Logger.h"
#include "StringConverter.h"
#include <pix3.h>

using namespace StringConverter;

namespace {
	std::array<uint32_t, static_cast<uint32_t>(MeshType::kCountOfMeshType)> pixColors = {
		PIX_COLOR(255, 0, 0),		// MeshType::kModel
		PIX_COLOR(255, 255, 0),		// MeshType::kPlane
		PIX_COLOR(255, 0, 255),		// MeshType::kBox
		PIX_COLOR(0, 255, 0),		// MeshType::kRing
		PIX_COLOR(0, 255, 255),		// MeshType::kCylinder
		PIX_COLOR(255, 255, 255),	// MeshType::kTree
		PIX_COLOR(128, 255, 128),	// MeshType::kLeaf
	};

	// メッシュタイプ名リスト
	std::array<std::string, static_cast<uint32_t>(MeshType::kCountOfMeshType)> meshTypeNames = {
		"Model",
		"Plane",
		"Box",
		"Ring",
		"Cylinder",
		"Tree",
		"Leaf"
	};

	// ブレンドモード名リスト
	std::array<std::string, static_cast<uint32_t>(BlendMode::kCountOfBlendMode)> blendModeNames = {
		"None",
		"Normal",
		"Additive",
		"Subtractive",
		"Multiplicative",
		"Screen"
	};

	// ポストエフェクト名リスト
	std::array<std::string, static_cast<uint32_t>(PostEffect::kCountOfPostEffect)> postEffectNames = {
		"Fullscreen",
		"Grayscale",
		"Vignette",
		"BoxFilter",
		"GaussianFilter",
		"LuminanceBasedOutline",
		"DepthBasedOutline",
		"RadialBlur",
		"Dissolve",
		"Noise"
	};

	constexpr uint32_t kMainCameraIndex = 1;	// メインカメラのインデックス
	constexpr uint32_t kDebugCameraIndex = 2;	// デバッグカメラのインデックス
}

Renderer::Renderer(Device *device)
	: device_(device)
	, gpuCbvSrvUavDescriptorHeap_(device->GetGpuCbvSrvUavDescriptorHeap())
	, cpuCbvSrvUavDescriptorHeap_(device->GetCpuCbvSrvUavDescriptorHeap())
	, commandList_(device->GetCommandList())
	, object3dRootSignature_(device->GetObject3dRootSignature())
	, ringObject3dRootSignature_(device->GetRingObject3dRootSignature())
	, particleRootSignature_(device->GetParticleRootSignature())
	, ringParticleRootSignature_(device->GetRingParticleRootSignature())
	, lineRootSignature_(device->GetLineRootSignature())
	, skyboxRootSignature_(device->GetSkyboxRootSignature())
	, raymarchingRootSignature_(device->GetRaymarchingRootSignature())
	, softBodyRootSignature_(device->GetSoftBodyRootSignature())
	, skinningRootSignature_(device->GetSkinningRootSignature())
	, initializeParticleRootSignature_(device->GetInitializeParticleRootSignature())
	, emitParticleRootSignature_(device->GetEmitParticleRootSignature())
	, updateParticleRootSignature_(device->GetUpdateParticleRootSignature())
	, createAABBRootSignature_(device->GetCreateAABBRootSignature())
	, depthStencilCopyRootSignature_(device->GetDepthStencilCopyRootSignature())
	, generateHiZMipMapRootSignature_(device->GetGenerateHiZMipMapRootSignature())
	, clearIndirectCommandStatesRootSignature_(device->GetClearIndirectCommandStatesRootSignature())
	, meshCullingRootSignature_(device->GetMeshCullingRootSignature())
	, calculateInstanceOffsetRootSignature_(device->GetCalculateInstanceOffsetRootSignature())
	, setInstanceCountRootSignature_(device->GetSetInstanceCountRootSignature())
	, setInstanceIndexRootSignature_(device->GetSetInstanceIndexRootSignature())
	, footprintRootSignature_(device->GetFootprintRootSignature())
	, footprintMapRootSignature_(device->GetFootprintMapRootSignature()) {
}

Renderer::~Renderer() = default;

void Renderer::Initialize(std::ofstream &logStream) {
	std::array<D3D12_BLEND_DESC, static_cast<uint32_t>(BlendMode::kCountOfBlendMode)> blendDescList{};

	// kBlendModeNoneのBlendDescの設定
	uint32_t blendModeIndex = static_cast<uint32_t>(BlendMode::kBlendModeNone);
	blendDescList[blendModeIndex].RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;	// 全ての色要素を書き込む

	// kBlendModeNormalのBlendDescの設定
	blendModeIndex = static_cast<uint32_t>(BlendMode::kBlendModeNormal);
	blendDescList[blendModeIndex].RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;	// 全ての色要素を書き込む
	blendDescList[blendModeIndex].RenderTarget[0].BlendEnable = true;									// ブレンドを有効化
	blendDescList[blendModeIndex].RenderTarget[0].SrcBlend = D3D12_BLEND_SRC_ALPHA;						// ソースのアルファ値を使用
	blendDescList[blendModeIndex].RenderTarget[0].DestBlend = D3D12_BLEND_INV_SRC_ALPHA;				// デスティネーションのアルファ値を使用
	blendDescList[blendModeIndex].RenderTarget[0].BlendOp = D3D12_BLEND_OP_ADD;							// ブレンド演算は加算
	blendDescList[blendModeIndex].RenderTarget[0].SrcBlendAlpha = D3D12_BLEND_ONE;						// ソースのアルファ値を使用
	blendDescList[blendModeIndex].RenderTarget[0].DestBlendAlpha = D3D12_BLEND_ZERO;					// デスティネーションのアルファ値は使用しない
	blendDescList[blendModeIndex].RenderTarget[0].BlendOpAlpha = D3D12_BLEND_OP_ADD;					// アルファブレンド演算は加算

	// kBlendModeAdditiveのBlendDescの設定
	blendModeIndex = static_cast<uint32_t>(BlendMode::kBlendModeAdditive);
	blendDescList[blendModeIndex].RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;	// 全ての色要素を書き込む
	blendDescList[blendModeIndex].RenderTarget[0].BlendEnable = true;									// ブレンドを有効化
	blendDescList[blendModeIndex].RenderTarget[0].SrcBlend = D3D12_BLEND_SRC_ALPHA;						// ソースのアルファ値を使用
	blendDescList[blendModeIndex].RenderTarget[0].DestBlend = D3D12_BLEND_ONE;							// デスティネーションのアルファ値を使用
	blendDescList[blendModeIndex].RenderTarget[0].BlendOp = D3D12_BLEND_OP_ADD;							// ブレンド演算は加算
	blendDescList[blendModeIndex].RenderTarget[0].SrcBlendAlpha = D3D12_BLEND_ONE;						// ソースのアルファ値を使用
	blendDescList[blendModeIndex].RenderTarget[0].DestBlendAlpha = D3D12_BLEND_ZERO;					// デスティネーションのアルファ値は使用しない
	blendDescList[blendModeIndex].RenderTarget[0].BlendOpAlpha = D3D12_BLEND_OP_ADD;					// アルファブレンド演算は加算

	// kBlendModeSubtractiveのBlendDescの設定
	blendModeIndex = static_cast<uint32_t>(BlendMode::kBlendModeSubtractive);
	blendDescList[blendModeIndex].RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;	// 全ての色要素を書き込む
	blendDescList[blendModeIndex].RenderTarget[0].BlendEnable = true;									// ブレンドを有効化
	blendDescList[blendModeIndex].RenderTarget[0].SrcBlend = D3D12_BLEND_SRC_ALPHA;						// ソースのアルファ値を使用
	blendDescList[blendModeIndex].RenderTarget[0].DestBlend = D3D12_BLEND_ONE;							// デスティネーションのアルファ値を使用
	blendDescList[blendModeIndex].RenderTarget[0].BlendOp = D3D12_BLEND_OP_REV_SUBTRACT;				// ブレンド演算は逆減算
	blendDescList[blendModeIndex].RenderTarget[0].SrcBlendAlpha = D3D12_BLEND_ONE;						// ソースのアルファ値を使用
	blendDescList[blendModeIndex].RenderTarget[0].DestBlendAlpha = D3D12_BLEND_ZERO;					// デスティネーションのアルファ値は使用しない
	blendDescList[blendModeIndex].RenderTarget[0].BlendOpAlpha = D3D12_BLEND_OP_ADD;					// アルファブレンド演算は加算

	// kBlendModeMultiplicativeのBlendDescの設定
	blendModeIndex = static_cast<uint32_t>(BlendMode::kBlendModeMultiplicative);
	blendDescList[blendModeIndex].RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;	// 全ての色要素を書き込む
	blendDescList[blendModeIndex].RenderTarget[0].BlendEnable = true;									// ブレンドを有効化
	blendDescList[blendModeIndex].RenderTarget[0].SrcBlend = D3D12_BLEND_ZERO;							// ソースのアルファ値は使用しない
	blendDescList[blendModeIndex].RenderTarget[0].DestBlend = D3D12_BLEND_SRC_COLOR;					// デスティネーションのアルファ値を使用
	blendDescList[blendModeIndex].RenderTarget[0].BlendOp = D3D12_BLEND_OP_ADD;							// ブレンド演算は加算
	blendDescList[blendModeIndex].RenderTarget[0].SrcBlendAlpha = D3D12_BLEND_ONE;						// ソースのアルファ値を使用
	blendDescList[blendModeIndex].RenderTarget[0].DestBlendAlpha = D3D12_BLEND_ZERO;					// デスティネーションのアルファ値は使用しない
	blendDescList[blendModeIndex].RenderTarget[0].BlendOpAlpha = D3D12_BLEND_OP_ADD;					// アルファブレンド演算は加算

	// kBlendModeScreenのBlendDescの設定
	blendModeIndex = static_cast<uint32_t>(BlendMode::kBlendModeScreen);
	blendDescList[blendModeIndex].RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;	// 全ての色要素を書き込む
	blendDescList[blendModeIndex].RenderTarget[0].BlendEnable = true;									// ブレンドを有効化
	blendDescList[blendModeIndex].RenderTarget[0].SrcBlend = D3D12_BLEND_INV_DEST_COLOR;				// ソースのアルファ値を使用
	blendDescList[blendModeIndex].RenderTarget[0].DestBlend = D3D12_BLEND_ONE;							// デスティネーションのアルファ値を使用
	blendDescList[blendModeIndex].RenderTarget[0].BlendOp = D3D12_BLEND_OP_ADD;							// ブレンド演算は加算
	blendDescList[blendModeIndex].RenderTarget[0].SrcBlendAlpha = D3D12_BLEND_ONE;						// ソースのアルファ値を使用
	blendDescList[blendModeIndex].RenderTarget[0].DestBlendAlpha = D3D12_BLEND_ZERO;					// デスティネーションのアルファ値は使用しない
	blendDescList[blendModeIndex].RenderTarget[0].BlendOpAlpha = D3D12_BLEND_OP_ADD;					// アルファブレンド演算は加算

	// RasterizerStateの設定
	D3D12_RASTERIZER_DESC noCullingRasterizerDesc{};
	noCullingRasterizerDesc.CullMode = D3D12_CULL_MODE_NONE;	// カリングしない
	noCullingRasterizerDesc.FillMode = D3D12_FILL_MODE_SOLID;	// 塗りつぶしモード

	// RasterizerStateの設定
	D3D12_RASTERIZER_DESC backCullingRasterizerDesc{};
	backCullingRasterizerDesc.CullMode = D3D12_CULL_MODE_BACK;	// 裏面をカリング
	backCullingRasterizerDesc.FillMode = D3D12_FILL_MODE_SOLID;	// 塗りつぶしモード

	// 深度バッファに書き込むDepthStencilStateの設定
	D3D12_DEPTH_STENCIL_DESC writeLessDepthStencilDesc{};
	writeLessDepthStencilDesc.DepthEnable = true;							// 深度バッファを使用
	writeLessDepthStencilDesc.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;	// 深度バッファに書き込む
	writeLessDepthStencilDesc.DepthFunc = D3D12_COMPARISON_FUNC_LESS;		// 深度比較関数

	// 深度バッファに書き込むDepthStencilStateの設定
	D3D12_DEPTH_STENCIL_DESC writeLessEqualDepthStencilDesc{};
	writeLessEqualDepthStencilDesc.DepthEnable = true;								// 深度バッファを使用
	writeLessEqualDepthStencilDesc.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;		// 深度バッファに書き込む
	writeLessEqualDepthStencilDesc.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;	// 深度比較関数

	// 深度バッファに書き込まないDepthStencilStateの設定
	D3D12_DEPTH_STENCIL_DESC noWriteLessEqualDepthStencilDesc{};
	noWriteLessEqualDepthStencilDesc.DepthEnable = true;							// 深度バッファを使用
	noWriteLessEqualDepthStencilDesc.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;	// 深度バッファに書き込まない
	noWriteLessEqualDepthStencilDesc.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;	// 深度比較関数

	// dxcCompilerの初期化
	IDxcUtils *dxcUtils = nullptr;
	IDxcCompiler3 *dxcCompiler = nullptr;
	HRESULT hr = DxcCreateInstance(CLSID_DxcUtils, IID_PPV_ARGS(&dxcUtils));
	assert(SUCCEEDED(hr));
	hr = DxcCreateInstance(CLSID_DxcCompiler, IID_PPV_ARGS(&dxcCompiler));
	assert(SUCCEEDED(hr));

	// includeのためのインターフェースを取得
	IDxcIncludeHandler *includeHandler = nullptr;
	hr = dxcUtils->CreateDefaultIncludeHandler(&includeHandler);
	assert(SUCCEEDED(hr));

	// Object3dのシェーダーのコンパイル
	Microsoft::WRL::ComPtr<IDxcBlob> object3dVSBlob = PipelineState::CompileShader(logStream, L"resources/shaders/Object3d.VS.hlsl", L"vs_6_0", dxcUtils, dxcCompiler, includeHandler);
	assert(object3dVSBlob);
	Microsoft::WRL::ComPtr<IDxcBlob> object3dPSBlob = PipelineState::CompileShader(logStream, L"resources/shaders/Object3d.PS.hlsl", L"ps_6_0", dxcUtils, dxcCompiler, includeHandler);
	assert(object3dPSBlob);

	// Particleのシェーダーのコンパイル
	Microsoft::WRL::ComPtr<IDxcBlob> particleVSBlob = PipelineState::CompileShader(logStream, L"resources/shaders/Particle.VS.hlsl", L"vs_6_0", dxcUtils, dxcCompiler, includeHandler);
	assert(particleVSBlob);
	Microsoft::WRL::ComPtr<IDxcBlob> particlePSBlob = PipelineState::CompileShader(logStream, L"resources/shaders/Particle.PS.hlsl", L"ps_6_0", dxcUtils, dxcCompiler, includeHandler);
	assert(particlePSBlob);

	// Lineのシェーダーのコンパイル
	Microsoft::WRL::ComPtr<IDxcBlob> lineVSBlob = PipelineState::CompileShader(logStream, L"resources/shaders/Line.VS.hlsl", L"vs_6_0", dxcUtils, dxcCompiler, includeHandler);
	assert(lineVSBlob);
	Microsoft::WRL::ComPtr<IDxcBlob> linePSBlob = PipelineState::CompileShader(logStream, L"resources/shaders/Line.PS.hlsl", L"ps_6_0", dxcUtils, dxcCompiler, includeHandler);
	assert(linePSBlob);

	// Skyboxのシェーダーのコンパイル
	Microsoft::WRL::ComPtr<IDxcBlob> skyboxVSBlob = PipelineState::CompileShader(logStream, L"resources/shaders/Skybox.VS.hlsl", L"vs_6_0", dxcUtils, dxcCompiler, includeHandler);
	assert(skyboxVSBlob);
	Microsoft::WRL::ComPtr<IDxcBlob> skyboxPSBlob = PipelineState::CompileShader(logStream, L"resources/shaders/Skybox.PS.hlsl", L"ps_6_0", dxcUtils, dxcCompiler, includeHandler);
	assert(skyboxPSBlob);

	// SoftBodyのシェーダーのコンパイル
	Microsoft::WRL::ComPtr<IDxcBlob> softBodyVSBlob = PipelineState::CompileShader(logStream, L"resources/shaders/SoftBody.VS.hlsl", L"vs_6_0", dxcUtils, dxcCompiler, includeHandler);
	assert(softBodyVSBlob);
	Microsoft::WRL::ComPtr<IDxcBlob> softBodyPSBlob = PipelineState::CompileShader(logStream, L"resources/shaders/SoftBody.PS.hlsl", L"ps_6_0", dxcUtils, dxcCompiler, includeHandler);
	assert(softBodyPSBlob);

	// Fullscreenのシェーダーのコンパイル
	Microsoft::WRL::ComPtr<IDxcBlob> fullscreenVSBlob = PipelineState::CompileShader(logStream, L"resources/shaders/Fullscreen.VS.hlsl", L"vs_6_0", dxcUtils, dxcCompiler, includeHandler);
	assert(fullscreenVSBlob);

	// Raymarchingのシェーダーのコンパイル
	Microsoft::WRL::ComPtr<IDxcBlob> raymarchingPSBlob = PipelineState::CompileShader(logStream, L"resources/shaders/Raymarching.PS.hlsl", L"ps_6_0", dxcUtils, dxcCompiler, includeHandler);
	assert(raymarchingPSBlob);

	// 葉のシェーダーのコンパイル
	Microsoft::WRL::ComPtr<IDxcBlob> leafPSBlob = PipelineState::CompileShader(logStream, L"resources/shaders/Leaf.PS.hlsl", L"ps_6_0", dxcUtils, dxcCompiler, includeHandler);
	assert(leafPSBlob);

	// スキニングのシェーダーのコンパイル
	Microsoft::WRL::ComPtr<IDxcBlob> skinningCSBlob = PipelineState::CompileShader(logStream, L"resources/shaders/Skinning.CS.hlsl", L"cs_6_0", dxcUtils, dxcCompiler, includeHandler);
	assert(skinningCSBlob);

	// パーティクル初期化のシェーダーのコンパイル
	Microsoft::WRL::ComPtr<IDxcBlob> initializeParticleCSBlob = PipelineState::CompileShader(logStream, L"resources/shaders/InitializeParticle.CS.hlsl", L"cs_6_0", dxcUtils, dxcCompiler, includeHandler);
	assert(initializeParticleCSBlob);

	// パーティクル発生のシェーダーのコンパイル
	Microsoft::WRL::ComPtr<IDxcBlob> emitParticleCSBlob = PipelineState::CompileShader(logStream, L"resources/shaders/EmitParticle.CS.hlsl", L"cs_6_0", dxcUtils, dxcCompiler, includeHandler);
	assert(emitParticleCSBlob);

	// パーティクル更新のシェーダーのコンパイル
	Microsoft::WRL::ComPtr<IDxcBlob> updateParticleCSBlob = PipelineState::CompileShader(logStream, L"resources/shaders/UpdateParticle.CS.hlsl", L"cs_6_0", dxcUtils, dxcCompiler, includeHandler);
	assert(updateParticleCSBlob);

	// AABB生成のシェーダーのコンパイル
	Microsoft::WRL::ComPtr<IDxcBlob> createAABBCSBlob = PipelineState::CompileShader(logStream, L"resources/shaders/CreateAABB.CS.hlsl", L"cs_6_0", dxcUtils, dxcCompiler, includeHandler);
	assert(createAABBCSBlob);

	// 深度ステンシルテクスチャコピーのシェーダーのコンパイル
	Microsoft::WRL::ComPtr<IDxcBlob> depthStencilCopyCSBlob = PipelineState::CompileShader(logStream, L"resources/shaders/DepthStencilCopy.CS.hlsl", L"cs_6_0", dxcUtils, dxcCompiler, includeHandler);
	assert(depthStencilCopyCSBlob);

	// HiZミップマップ生成のシェーダーのコンパイル
	Microsoft::WRL::ComPtr<IDxcBlob> generateHiZMipMapCSBlob = PipelineState::CompileShader(logStream, L"resources/shaders/GenerateHiZMipMap.CS.hlsl", L"cs_6_0", dxcUtils, dxcCompiler, includeHandler);
	assert(generateHiZMipMapCSBlob);

	// 間接コマンド用集計状態データのクリア用シェーダーのコンパイル
	Microsoft::WRL::ComPtr<IDxcBlob> clearIndirectCommandStatesCSBlob = PipelineState::CompileShader(logStream, L"resources/shaders/ClearIndirectCommandStates.CS.hlsl", L"cs_6_0", dxcUtils, dxcCompiler, includeHandler);
	assert(clearIndirectCommandStatesCSBlob);

	// メッシュカリングのシェーダーのコンパイル
	Microsoft::WRL::ComPtr<IDxcBlob> meshCullingCSBlob = PipelineState::CompileShader(logStream, L"resources/shaders/MeshCulling.CS.hlsl", L"cs_6_0", dxcUtils, dxcCompiler, includeHandler);
	assert(meshCullingCSBlob);

	// インスタンスオフセットの計算用シェーダーのコンパイル
	Microsoft::WRL::ComPtr<IDxcBlob> calculateInstanceOffsetCSBlob = PipelineState::CompileShader(logStream, L"resources/shaders/CalculateInstanceOffset.CS.hlsl", L"cs_6_0", dxcUtils, dxcCompiler, includeHandler);
	assert(calculateInstanceOffsetCSBlob);

	// インスタンス数の反映用シェーダーのコンパイル
	Microsoft::WRL::ComPtr<IDxcBlob> setInstanceCountCSBlob = PipelineState::CompileShader(logStream, L"resources/shaders/SetInstanceCount.CS.hlsl", L"cs_6_0", dxcUtils, dxcCompiler, includeHandler);
	assert(setInstanceCountCSBlob);

	// インスタンスインデックスの反映用シェーダーのコンパイル
	Microsoft::WRL::ComPtr<IDxcBlob> setInstanceIndexCSBlob = PipelineState::CompileShader(logStream, L"resources/shaders/SetInstanceIndex.CS.hlsl", L"cs_6_0", dxcUtils, dxcCompiler, includeHandler);
	assert(setInstanceIndexCSBlob);

	// フットプリントのシェーダーのコンパイル
	Microsoft::WRL::ComPtr<IDxcBlob> footprintCSBlob = PipelineState::CompileShader(logStream, L"resources/shaders/FootprintStamp.CS.hlsl", L"cs_6_0", dxcUtils, dxcCompiler, includeHandler);
	assert(footprintCSBlob);

	// フットプリントマップのシェーダーのコンパイル
	Microsoft::WRL::ComPtr<IDxcBlob> footprintMapCSBlob = PipelineState::CompileShader(logStream, L"resources/shaders/FootprintMap.CS.hlsl", L"cs_6_0", dxcUtils, dxcCompiler, includeHandler);
	assert(footprintMapCSBlob);

	std::array<Microsoft::WRL::ComPtr<IDxcBlob>, static_cast<uint32_t>(PostEffect::kCountOfPostEffect)> postEffectPSBlob;
	for (size_t i = 0; i < static_cast<size_t>(PostEffect::kCountOfPostEffect); i++) {
		// ポストエフェクトのシェーダーのコンパイル
		const std::string filePath = "resources/shaders/" + postEffectNames[i] + ".PS.hlsl";
		postEffectPSBlob[i] = PipelineState::CompileShader(logStream, ConvertString(filePath), L"ps_6_0", dxcUtils, dxcCompiler, includeHandler);
		assert(postEffectPSBlob[i]);

		// ポストエフェクト用ルートシグネチャの設定
		postEffectRootSignature_[i] = device_->GetPostEffectRootSignature(static_cast<PostEffect>(i));

		// ポストエフェクト用パイプラインステートの生成
		postEffectPipelineState_[i] = PipelineState()
			.AddRenderTargetFormat(DXGI_FORMAT_R8G8B8A8_UNORM_SRGB)											// RTVのフォーマット
			.SetBlendState(blendDescList[static_cast<uint32_t>(BlendMode::kBlendModeNone)])					// BlendState
			.SetRasterizer(noCullingRasterizerDesc)															// RasterizerState
			.SetDepthState({ .DepthEnable = false })														// DepthStencilState
			.SetVertexShader(fullscreenVSBlob->GetBufferPointer(), fullscreenVSBlob->GetBufferSize())		// 頂点シェーダー
			.SetPixelShader(postEffectPSBlob[i]->GetBufferPointer(), postEffectPSBlob[i]->GetBufferSize())	// ピクセルシェーダー
			.SetPrimitiveTopologyType(D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE)								// プリミティブトポロジー
			.Create(device_->GetDevice(), postEffectRootSignature_[i]);
		Logger::Log(logStream, "Create " + postEffectNames[i] + "PipelineState\n");
		postEffectPipelineState_[i]->SetName(ConvertString(postEffectNames[i] + "PipelineState").c_str());
	}

	// メッシュ描画設定の設定
	SetMeshRenderConfig(MeshType::kModel, { .rasterizerDesc = backCullingRasterizerDesc, .psBlob = object3dPSBlob.Get(), .rootSignature = object3dRootSignature_ });
	SetMeshRenderConfig(MeshType::kPlane, { .rasterizerDesc = backCullingRasterizerDesc, .psBlob = object3dPSBlob.Get(), .rootSignature = object3dRootSignature_ });
	SetMeshRenderConfig(MeshType::kBox, { .rasterizerDesc = backCullingRasterizerDesc, .psBlob = object3dPSBlob.Get(), .rootSignature = object3dRootSignature_ });
	SetMeshRenderConfig(MeshType::kRing, { .rasterizerDesc = backCullingRasterizerDesc, .psBlob = object3dPSBlob.Get(), .rootSignature = ringObject3dRootSignature_ });
	SetMeshRenderConfig(MeshType::kCylinder, { .rasterizerDesc = noCullingRasterizerDesc, .psBlob = object3dPSBlob.Get(), .rootSignature = object3dRootSignature_ });
	SetMeshRenderConfig(MeshType::kBranch, { .rasterizerDesc = noCullingRasterizerDesc, .psBlob = object3dPSBlob.Get(), .rootSignature = object3dRootSignature_ });
	SetMeshRenderConfig(MeshType::kLeaf, { .rasterizerDesc = noCullingRasterizerDesc, .psBlob = leafPSBlob.Get(), .rootSignature = object3dRootSignature_ });

	// Mesh用パイプラインステートの生成
	for (size_t i = 0; i < static_cast<size_t>(MeshType::kCountOfMeshType); i++) {
		for (size_t j = 0; j < static_cast<size_t>(BlendMode::kCountOfBlendMode); j++) {
			IDxcBlob *psBlob = meshRenderConfig_[i].psBlob;
			meshPipelineState_[i][j] = PipelineState()
				.AddInput("POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT)	// 頂点座標
				.AddInput("TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT)			// テクスチャ座標
				.AddInput("NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT)		// 法線ベクトル
				.AddRenderTargetFormat(DXGI_FORMAT_R8G8B8A8_UNORM_SRGB)										// RTVのフォーマット
				.SetBlendState(blendDescList[j])															// BlendState
				.SetRasterizer(meshRenderConfig_[i].rasterizerDesc)											// RasterizerState
				.SetDepthState(writeLessEqualDepthStencilDesc)												// DepthStencilState
				.SetVertexShader(object3dVSBlob->GetBufferPointer(), object3dVSBlob->GetBufferSize())		// 頂点シェーダー
				.SetPixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize())						// ピクセルシェーダー
				.SetPrimitiveTopologyType(D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE)							// プリミティブトポロジー
				.Create(device_->GetDevice(), meshRenderConfig_[i].rootSignature);
			const std::string logMessage = "Create MeshPipelineState : " + blendModeNames[j] + " " + meshTypeNames[i] + "\n";
			Logger::Log(logStream, logMessage);
			meshPipelineState_[i][j]->SetName(ConvertString(blendModeNames[j] + "Blend" + meshTypeNames[i] + "PipelineState").c_str());
		}
	}

	// メッシュパーティクル描画設定の設定
	SetMeshParticleRenderConfig(MeshType::kModel, { .rasterizerDesc = backCullingRasterizerDesc, .rootSignature = particleRootSignature_ });
	SetMeshParticleRenderConfig(MeshType::kPlane, { .rasterizerDesc = backCullingRasterizerDesc, .rootSignature = particleRootSignature_ });
	SetMeshParticleRenderConfig(MeshType::kBox, { .rasterizerDesc = backCullingRasterizerDesc, .rootSignature = particleRootSignature_ });
	SetMeshParticleRenderConfig(MeshType::kRing, { .rasterizerDesc = backCullingRasterizerDesc, .rootSignature = ringParticleRootSignature_ });
	SetMeshParticleRenderConfig(MeshType::kCylinder, { .rasterizerDesc = noCullingRasterizerDesc, .rootSignature = particleRootSignature_ });
	SetMeshParticleRenderConfig(MeshType::kBranch, { .rasterizerDesc = noCullingRasterizerDesc, .rootSignature = particleRootSignature_ });
	SetMeshParticleRenderConfig(MeshType::kLeaf, { .rasterizerDesc = noCullingRasterizerDesc, .rootSignature = particleRootSignature_ });

	// MeshParticle用パイプラインステートの生成
	for (size_t i = 0; i < static_cast<size_t>(MeshType::kCountOfMeshType); i++) {
		for (size_t j = 0; j < static_cast<size_t>(BlendMode::kCountOfBlendMode); j++) {
			meshParticlePipelineState_[i][j] = PipelineState()
				.AddInput("POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT)	// 頂点座標
				.AddInput("TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT)			// テクスチャ座標
				.AddInput("NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT)		// 法線ベクトル
				.AddRenderTargetFormat(DXGI_FORMAT_R8G8B8A8_UNORM_SRGB)										// RTVのフォーマット
				.SetBlendState(blendDescList[j])															// BlendState
				.SetRasterizer(meshParticleRenderConfig_[i].rasterizerDesc)									// RasterizerState
				.SetDepthState(noWriteLessEqualDepthStencilDesc)											// DepthStencilState
				.SetVertexShader(particleVSBlob->GetBufferPointer(), particleVSBlob->GetBufferSize())		// 頂点シェーダー
				.SetPixelShader(particlePSBlob->GetBufferPointer(), particlePSBlob->GetBufferSize())		// ピクセルシェーダー
				.SetPrimitiveTopologyType(D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE)							// プリミティブトポロジー
				.Create(device_->GetDevice(), meshParticleRenderConfig_[i].rootSignature);
			const std::string logMessage = "Create ParticlePipelineState : " + blendModeNames[j] + " " + meshTypeNames[i] + "\n";
			Logger::Log(logStream, logMessage);
			meshParticlePipelineState_[i][j]->SetName(ConvertString(blendModeNames[j] + "Blend" + meshTypeNames[i] + "ParticlePipelineState").c_str());
		}
	}

	// 各ブレンドモードのSprite用パイプラインステートの生成
	for (uint32_t i = 0; i < static_cast<uint32_t>(BlendMode::kCountOfBlendMode); i++) {
		spritePipelineState_[i] = PipelineState()
			.AddInput("POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT)	// 頂点座標
			.AddInput("TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT)			// テクスチャ座標
			.AddInput("NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT)		// 法線ベクトル
			.AddRenderTargetFormat(DXGI_FORMAT_R8G8B8A8_UNORM_SRGB)										// RTVのフォーマット
			.SetBlendState(blendDescList[i])															// BlendState
			.SetRasterizer(noCullingRasterizerDesc)														// RasterizerState
			.SetDepthState(noWriteLessEqualDepthStencilDesc)											// DepthStencilState
			.SetVertexShader(object3dVSBlob->GetBufferPointer(), object3dVSBlob->GetBufferSize())		// 頂点シェーダー
			.SetPixelShader(object3dPSBlob->GetBufferPointer(), object3dPSBlob->GetBufferSize())		// ピクセルシェーダー
			.SetPrimitiveTopologyType(D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE)							// プリミティブトポロジー
			.Create(device_->GetDevice(), object3dRootSignature_);
		const std::string logMessage = "Create SpritePipelineState : " + blendModeNames[i] + "\n";
		Logger::Log(logStream, logMessage);
		spritePipelineState_[i]->SetName(ConvertString(blendModeNames[i] + "BlendSpritePipelineState").c_str());
	}

	// Line用パイプラインステートの生成
	linePipelineState_ = PipelineState()
		.AddRenderTargetFormat(DXGI_FORMAT_R8G8B8A8_UNORM_SRGB)							// RTVのフォーマット
		.SetBlendState(blendDescList[static_cast<uint32_t>(BlendMode::kBlendModeNone)])	// BlendState
		.SetRasterizer(noCullingRasterizerDesc)											// RasterizerState
		.SetDepthState(noWriteLessEqualDepthStencilDesc)								// DepthStencilState
		.SetVertexShader(lineVSBlob->GetBufferPointer(), lineVSBlob->GetBufferSize())	// 頂点シェーダー
		.SetPixelShader(linePSBlob->GetBufferPointer(), linePSBlob->GetBufferSize())	// ピクセルシェーダー
		.SetPrimitiveTopologyType(D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE)					// プリミティブトポロジー
		.Create(device_->GetDevice(), lineRootSignature_);
	Logger::Log(logStream, "Create LinePipelineState\n");
	linePipelineState_->SetName(L"LinePipelineState");

	// Skybox用パイプラインステートの生成
	skyboxPipelineState_ = PipelineState()
		.AddInput("POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT)	// 頂点座標
		.AddRenderTargetFormat(DXGI_FORMAT_R8G8B8A8_UNORM_SRGB)										// RTVのフォーマット
		.SetBlendState(blendDescList[static_cast<uint32_t>(BlendMode::kBlendModeNone)])				// BlendState
		.SetRasterizer(noCullingRasterizerDesc)														// RasterizerState
		.SetDepthState(noWriteLessEqualDepthStencilDesc)											// DepthStencilState
		.SetVertexShader(skyboxVSBlob->GetBufferPointer(), skyboxVSBlob->GetBufferSize())			// 頂点シェーダー
		.SetPixelShader(skyboxPSBlob->GetBufferPointer(), skyboxPSBlob->GetBufferSize())			// ピクセルシェーダー
		.SetPrimitiveTopologyType(D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE)							// プリミティブトポロジー
		.Create(device_->GetDevice(), skyboxRootSignature_);
	Logger::Log(logStream, "Create SkyboxPipelineState\n");
	skyboxPipelineState_->SetName(L"SkyboxPipelineState");

	// SoftBody用パイプラインステートの生成
	softBodyPipelineState_ = PipelineState()
		.AddInput("POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT)	// 頂点座標
		.AddRenderTargetFormat(DXGI_FORMAT_R8G8B8A8_UNORM_SRGB)										// RTVのフォーマット
		.SetBlendState(blendDescList[static_cast<uint32_t>(BlendMode::kBlendModeNone)])				// BlendState
		.SetRasterizer(backCullingRasterizerDesc)													// RasterizerState
		.SetDepthState(writeLessEqualDepthStencilDesc)												// DepthStencilState
		.SetVertexShader(softBodyVSBlob->GetBufferPointer(), softBodyVSBlob->GetBufferSize())		// 頂点シェーダー
		.SetPixelShader(softBodyPSBlob->GetBufferPointer(), softBodyPSBlob->GetBufferSize())		// ピクセルシェーダー
		.SetPrimitiveTopologyType(D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE)							// プリミティブトポロジー
		.Create(device_->GetDevice(), softBodyRootSignature_);
	Logger::Log(logStream, "Create SoftBodyPipelineState\n");
	softBodyPipelineState_->SetName(L"SoftBodyPipelineState");

	// Raymarching用パイプラインステートの生成
	raymarchingPipelineState_ = PipelineState()
		.AddRenderTargetFormat(DXGI_FORMAT_R8G8B8A8_UNORM_SRGB)										// RTVのフォーマット
		.SetBlendState(blendDescList[static_cast<uint32_t>(BlendMode::kBlendModeNone)])				// BlendState
		.SetRasterizer(noCullingRasterizerDesc)														// RasterizerState
		.SetDepthState({ .DepthEnable = false })													// DepthStencilState
		.SetVertexShader(fullscreenVSBlob->GetBufferPointer(), fullscreenVSBlob->GetBufferSize())	// 頂点シェーダー
		.SetPixelShader(raymarchingPSBlob->GetBufferPointer(), raymarchingPSBlob->GetBufferSize())	// ピクセルシェーダー
		.SetPrimitiveTopologyType(D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE)							// プリミティブトポロジー
		.Create(device_->GetDevice(), raymarchingRootSignature_);
	Logger::Log(logStream, "Create RaymarchingPipelineState\n");
	raymarchingPipelineState_->SetName(L"RaymarchingPipelineState");

	// スキニング用パイプラインステートの生成
	skinningPipelineState_ = PipelineState()
		.SetComputeShader(skinningCSBlob->GetBufferPointer(), skinningCSBlob->GetBufferSize())	// コンピュートシェーダー
		.Create(device_->GetDevice(), skinningRootSignature_);
	Logger::Log(logStream, "Create SkinningPipelineState\n");
	skinningPipelineState_->SetName(L"SkinningPipelineState");

	// パーティクル初期化用パイプラインステートの生成
	initializeParticlePipelineState_ = PipelineState()
		.SetComputeShader(initializeParticleCSBlob->GetBufferPointer(), initializeParticleCSBlob->GetBufferSize())	// コンピュートシェーダー
		.Create(device_->GetDevice(), initializeParticleRootSignature_);
	Logger::Log(logStream, "Create InitializeParticlePipelineState\n");
	initializeParticlePipelineState_->SetName(L"InitializeParticlePipelineState");

	// パーティクル発生用パイプラインステートの生成
	emitParticlePipelineState_ = PipelineState()
		.SetComputeShader(emitParticleCSBlob->GetBufferPointer(), emitParticleCSBlob->GetBufferSize())	// コンピュートシェーダー
		.Create(device_->GetDevice(), emitParticleRootSignature_);
	Logger::Log(logStream, "Create EmitParticlePipelineState\n");
	emitParticlePipelineState_->SetName(L"EmitParticlePipelineState");

	// パーティクル更新用パイプラインステートの生成
	updateParticlePipelineState_ = PipelineState()
		.SetComputeShader(updateParticleCSBlob->GetBufferPointer(), updateParticleCSBlob->GetBufferSize())	// コンピュートシェーダー
		.Create(device_->GetDevice(), updateParticleRootSignature_);
	Logger::Log(logStream, "Create UpdateParticlePipelineState\n");
	updateParticlePipelineState_->SetName(L"UpdateParticlePipelineState");

	// AABB生成用パイプラインステートの生成
	createAABBPipelineState_ = PipelineState()
		.SetComputeShader(createAABBCSBlob->GetBufferPointer(), createAABBCSBlob->GetBufferSize())	// コンピュートシェーダー
		.Create(device_->GetDevice(), createAABBRootSignature_);
	Logger::Log(logStream, "Create CreateAABBPipelineState\n");
	createAABBPipelineState_->SetName(L"CreateAABBPipelineState");

	// 深度ステンシルテクスチャコピー用パイプラインステートの生成
	depthStencilCopyPipelineState_ = PipelineState()
		.SetComputeShader(depthStencilCopyCSBlob->GetBufferPointer(), depthStencilCopyCSBlob->GetBufferSize())	// コンピュートシェーダー
		.Create(device_->GetDevice(), depthStencilCopyRootSignature_);
	Logger::Log(logStream, "Create DepthStencilCopyPipelineState\n");
	depthStencilCopyPipelineState_->SetName(L"DepthStencilCopyPipelineState");

	// HiZミップマップ生成用パイプラインステートの生成
	generateHiZMipMapPipelineState_ = PipelineState()
		.SetComputeShader(generateHiZMipMapCSBlob->GetBufferPointer(), generateHiZMipMapCSBlob->GetBufferSize())	// コンピュートシェーダー
		.Create(device_->GetDevice(), generateHiZMipMapRootSignature_);
	Logger::Log(logStream, "Create GenerateHiZMipMapPipelineState\n");
	generateHiZMipMapPipelineState_->SetName(L"GenerateHiZMipMapPipelineState");

	// 間接コマンド用集計状態データのクリア用パイプラインステートの生成
	clearIndirectCommandStatesPipelineState_ = PipelineState()
		.SetComputeShader(clearIndirectCommandStatesCSBlob->GetBufferPointer(), clearIndirectCommandStatesCSBlob->GetBufferSize())	// コンピュートシェーダー
		.Create(device_->GetDevice(), clearIndirectCommandStatesRootSignature_);
	Logger::Log(logStream, "Create ClearIndirectCommandStatesPipelineState\n");
	clearIndirectCommandStatesPipelineState_->SetName(L"ClearIndirectCommandStatesPipelineState");

	// メッシュカリング用パイプラインステートの生成
	meshCullingPipelineState_ = PipelineState()
		.SetComputeShader(meshCullingCSBlob->GetBufferPointer(), meshCullingCSBlob->GetBufferSize())	// コンピュートシェーダー
		.Create(device_->GetDevice(), meshCullingRootSignature_);
	Logger::Log(logStream, "Create MeshCullingPipelineState\n");
	meshCullingPipelineState_->SetName(L"MeshCullingPipelineState");

	// インスタンスオフセットの計算用パイプラインステートの生成
	calculateInstanceOffsetPipelineState_ = PipelineState()
		.SetComputeShader(calculateInstanceOffsetCSBlob->GetBufferPointer(), calculateInstanceOffsetCSBlob->GetBufferSize())	// コンピュートシェーダー
		.Create(device_->GetDevice(), calculateInstanceOffsetRootSignature_);
	Logger::Log(logStream, "Create CalculateInstanceOffsetPipelineState\n");
	calculateInstanceOffsetPipelineState_->SetName(L"CalculateInstanceOffsetPipelineState");

	// インスタンス数の反映用パイプラインステートの生成
	setInstanceCountPipelineState_ = PipelineState()
		.SetComputeShader(setInstanceCountCSBlob->GetBufferPointer(), setInstanceCountCSBlob->GetBufferSize())	// コンピュートシェーダー
		.Create(device_->GetDevice(), setInstanceCountRootSignature_);
	Logger::Log(logStream, "Create SetInstanceCountPipelineState\n");
	setInstanceCountPipelineState_->SetName(L"SetInstanceCountPipelineState");

	// インスタンスインデックスの反映用パイプラインステートの生成
	setInstanceIndexPipelineState_ = PipelineState()
		.SetComputeShader(setInstanceIndexCSBlob->GetBufferPointer(), setInstanceIndexCSBlob->GetBufferSize())	// コンピュートシェーダー
		.Create(device_->GetDevice(), setInstanceIndexRootSignature_);
	Logger::Log(logStream, "Create SetInstanceIndexPipelineState\n");
	setInstanceIndexPipelineState_->SetName(L"SetInstanceIndexPipelineState");

	// フットプリント用パイプラインステートの生成
	footprintPipelineState_ = PipelineState()
		.SetComputeShader(footprintCSBlob->GetBufferPointer(), footprintCSBlob->GetBufferSize())	// コンピュートシェーダー
		.Create(device_->GetDevice(), footprintRootSignature_);
	Logger::Log(logStream, "Create FootprintPipelineState\n");
	footprintPipelineState_->SetName(L"FootprintPipelineState");

	// フットプリントマップ用パイプラインステートの生成
	footprintMapPipelineState_ = PipelineState()
		.SetComputeShader(footprintMapCSBlob->GetBufferPointer(), footprintMapCSBlob->GetBufferSize())	// コンピュートシェーダー
		.Create(device_->GetDevice(), footprintMapRootSignature_);
	Logger::Log(logStream, "Create FootprintMapPipelineState\n");
	footprintMapPipelineState_->SetName(L"FootprintMapPipelineState");

	// コマンドシグネチャの引数設定
	D3D12_INDIRECT_ARGUMENT_DESC argumentDescList[4] = {};
	argumentDescList[0].Type = D3D12_INDIRECT_ARGUMENT_TYPE_CONSTANT;
	argumentDescList[0].Constant.RootParameterIndex = 1;
	argumentDescList[0].Constant.DestOffsetIn32BitValues = 0;
	argumentDescList[0].Constant.Num32BitValuesToSet = 1;
	argumentDescList[1].Type = D3D12_INDIRECT_ARGUMENT_TYPE_VERTEX_BUFFER_VIEW;
	argumentDescList[1].VertexBuffer.Slot = 0;
	argumentDescList[2].Type = D3D12_INDIRECT_ARGUMENT_TYPE_INDEX_BUFFER_VIEW;
	argumentDescList[3].Type = D3D12_INDIRECT_ARGUMENT_TYPE_DRAW_INDEXED;

	// コマンドシグネチャの設定
	D3D12_COMMAND_SIGNATURE_DESC commandSignatureDesc = {};
	commandSignatureDesc.pArgumentDescs = argumentDescList;
	commandSignatureDesc.NumArgumentDescs = _countof(argumentDescList);
	commandSignatureDesc.ByteStride = sizeof(IndirectCommand);

	// コマンドシグネチャの生成
	for (size_t i = 0; i < static_cast<size_t>(MeshType::kCountOfMeshType); i++) {
		hr = device_->GetDevice()->CreateCommandSignature(&commandSignatureDesc, meshRenderConfig_[i].rootSignature, IID_PPV_ARGS(&meshCommandSignature_[i]));
		assert(SUCCEEDED(hr));
	}
}

void Renderer::InitializeParticle() {
	// DescriptorHeapを設定する
	ID3D12DescriptorHeap *descriptorHeaps[] = { gpuCbvSrvUavDescriptorHeap_->GetDescriptorHeap() };
	commandList_->SetDescriptorHeaps(1, descriptorHeaps);

	// RootSignatureとPipelineStateを設定する
	commandList_->SetComputeRootSignature(initializeParticleRootSignature_);
	commandList_->SetPipelineState(initializeParticlePipelineState_.Get());

	// リソースバインディング
	gpuCbvSrvUavDescriptorHeap_->BindToCompute(1, world_->GetFreeListIndexHandle());
	gpuCbvSrvUavDescriptorHeap_->BindToCompute(2, world_->GetFreeListHandle());

	registry_->ForEach<ParticleGroup>([&](Entity entity, ParticleGroup *particleGroup) {
		if (!particleGroup->meshName.empty()) {
			// リソースバインディング
			gpuCbvSrvUavDescriptorHeap_->BindToCompute(0, particleGroup->uavHandle);

			// 実行
			commandList_->Dispatch(1, 1, 1);
		}
		}, exclude<Disabled>());
}

void Renderer::Render() {
	// パーティクルの発生
	EmitParticle();

	// パーティクルの更新
	UpdateParticle();

	// AABBの生成
	CreateAABB();

	// スキニングの実行
	Skinning();

	// 深度ステンシルテクスチャのHiZテクスチャへのコピー
	CopyDepthToHiZ();

	// HiZミップマップの生成
	GenerateHiZMipMap();

	// 間接コマンド用集計状態データのクリア
	ClearIndirectCommandStates();

	// メッシュカリングの実行
	MeshCulling();

	// 累積和計算の実行
	CalculateInstanceOffset();

	// インスタンス数の反映
	SetInstanceCount();

	// インスタンスインデックスの反映
	SetInstanceIndex();

	// フットプリントの実行
	Footprint();

	// 結果マップの読み込み
	if (world_->IsResult()) {
		LoadResultMap();
		world_->SetResult(false);
	}

	// フットプリントマップのコピー
	world_->CopyFootprintMapBuffer();

	// シーンビューの描画
	RenderSceneView();

	// ゲームビューの描画	
	RenderGameView();

#ifdef USE_IMGUI
	// スワップチェーンの設定
	device_->SetupSwapChain();
	return;
#endif // USE_IMGUI

	// リリース構成の描画
	RenderRelease();
}

void Renderer::SetRegistry(Registry *registry) {
	assert(registry);
	registry_ = registry;
}

void Renderer::SetWorld(World *world) {
	assert(world);
	world_ = world;
}

void Renderer::SetGPUDataPools(GPUDataPools *gpuDataPools) {
	assert(gpuDataPools);
	gpuDataPools_ = gpuDataPools;
}

void Renderer::SetDebugRenderer(DebugRenderer *debugRenderer) {
	assert(debugRenderer);
	debugRenderer_ = debugRenderer;
}

void Renderer::SetMeshManager(MeshManager *meshManager) {
	assert(meshManager);
	meshManager_ = meshManager;
}

void Renderer::SetTextureManager(TextureManager *textureManager) {
	assert(textureManager);
	textureManager_ = textureManager;
}

void Renderer::SetModelManager(ModelManager *modelManager) {
	assert(modelManager);
	modelManager_ = modelManager;
}

void Renderer::SetSkinClusterManager(SkinClusterManager *skinClusterManager) {
	assert(skinClusterManager);
	skinClusterManager_ = skinClusterManager;
}

void Renderer::SetParticleManager(ParticleManager *particleManager) {
	assert(particleManager);
	particleManager_ = particleManager;
}

void Renderer::SetFootprintManager(FootprintManager *footprintManager) {
	assert(footprintManager);
	footprintManager_ = footprintManager;
}

void Renderer::EmitParticle() {
	// DescriptorHeapを設定する
	ID3D12DescriptorHeap *descriptorHeaps[] = { gpuCbvSrvUavDescriptorHeap_->GetDescriptorHeap() };
	commandList_->SetDescriptorHeaps(1, descriptorHeaps);

	// RootSignatureとPipelineStateを設定する
	commandList_->SetComputeRootSignature(emitParticleRootSignature_);
	commandList_->SetPipelineState(emitParticlePipelineState_.Get());

	// リソースバインディング
	world_->GetConstantBuffer(ConstantBufferType::kEmitterSphere)->BindToCompute(0, 0);
	world_->GetConstantBuffer(ConstantBufferType::kPerFrame)->BindToCompute(1, 0);
	gpuCbvSrvUavDescriptorHeap_->BindToCompute(3, world_->GetFreeListIndexHandle());
	gpuCbvSrvUavDescriptorHeap_->BindToCompute(4, world_->GetFreeListHandle());

	registry_->ForEach<ParticleGroup>([&](Entity entity, ParticleGroup *particleGroup) {
		if (!particleGroup->meshName.empty()) {
			// リソースバインディング
			gpuCbvSrvUavDescriptorHeap_->BindToCompute(2, particleGroup->uavHandle);

			// 実行
			commandList_->Dispatch(1, 1, 1);

			// UAVバリアの設定
			if (Resource *particleResource = particleManager_->GetParticleResource(particleGroup->resourceHandle)) {
				particleResource->UAVBarrier();
			}
		}
		}, exclude<Disabled>());
}

void Renderer::UpdateParticle() {
	// RootSignatureとPipelineStateを設定する
	commandList_->SetComputeRootSignature(updateParticleRootSignature_);
	commandList_->SetPipelineState(updateParticlePipelineState_.Get());

	// リソースバインディング
	world_->GetConstantBuffer(ConstantBufferType::kPerFrame)->BindToCompute(0, 0);
	gpuCbvSrvUavDescriptorHeap_->BindToCompute(2, world_->GetFreeListIndexHandle());
	gpuCbvSrvUavDescriptorHeap_->BindToCompute(3, world_->GetFreeListHandle());

	registry_->ForEach<ParticleGroup>([&](Entity entity, ParticleGroup *particleGroup) {
		if (!particleGroup->meshName.empty()) {
			// リソースバインディング
			gpuCbvSrvUavDescriptorHeap_->BindToCompute(1, particleGroup->uavHandle);

			// 実行
			commandList_->Dispatch(1, 1, 1);
		}
		}, exclude<Disabled>());
}

void Renderer::Skinning() {
	// RootSignatureとPipelineStateを設定する
	commandList_->SetComputeRootSignature(skinningRootSignature_);
	commandList_->SetPipelineState(skinningPipelineState_.Get());

	registry_->ForEach<Model, SkinMesh>([&](Entity entity, Model *model, SkinMesh *skinMesh) {
		// リソースバインディング
		ModelAsset *modelAsset = modelManager_->FindModel(model->name);
		if (modelAsset) {
			size_t vertexCount = meshManager_->GetVertexCount(modelAsset->modelData.meshes.back().meshName);
			commandList_->SetComputeRoot32BitConstants(0, 1, &vertexCount, 0);
			gpuCbvSrvUavDescriptorHeap_->BindToCompute(1, skinClusterManager_->GetPaletteSRVHandle(modelAsset->skinClusterHandle));
			gpuCbvSrvUavDescriptorHeap_->BindToCompute(2, skinClusterManager_->GetVertexSRVHandle(modelAsset->skinClusterHandle));
			gpuCbvSrvUavDescriptorHeap_->BindToCompute(3, skinClusterManager_->GetInfluenceSRVHandle(modelAsset->skinClusterHandle));
			gpuCbvSrvUavDescriptorHeap_->BindToCompute(4, skinClusterManager_->GetVertexUAVHandle(modelAsset->skinClusterHandle));

			// 実行
			commandList_->Dispatch((static_cast<uint32_t>(vertexCount) + 1023) / 1024, 1, 1);
		}
		}, exclude<Disabled>());
}

void Renderer::CreateAABB() {
	const uint32_t meshCount = gpuDataPools_->drawMeshDataPool->GetCount();
	if (meshCount < 1) {
		return;
	}

	// RootSignatureとPipelineStateの設定
	commandList_->SetComputeRootSignature(createAABBRootSignature_);
	commandList_->SetPipelineState(createAABBPipelineState_.Get());

	// リソースバインディング
	gpuCbvSrvUavDescriptorHeap_->BindToCompute(0, gpuDataPools_->meshInfoForAABBPool->GetSrvHandle());
	gpuCbvSrvUavDescriptorHeap_->BindToCompute(1, gpuDataPools_->vertexDataForAABBPool->GetSrvHandle());
	gpuCbvSrvUavDescriptorHeap_->BindToCompute(2, world_->GetAABBUAVHandle());

	// 実行
	commandList_->Dispatch(meshCount, 1, 1);
}

void Renderer::CopyDepthToHiZ() {
	float viewportWidth = device_->GetViewport().Width;
	if (viewportWidth <= 0.0f) {
		return;
	}

	float viewportHeight = device_->GetViewport().Height;
	if (viewportHeight <= 0.0f) {
		return;
	}

	// RootSignatureとPipelineStateの設定
	commandList_->SetComputeRootSignature(depthStencilCopyRootSignature_);
	commandList_->SetPipelineState(depthStencilCopyPipelineState_.Get());

	// リソースバインディング
	gpuCbvSrvUavDescriptorHeap_->BindToCompute(0, world_->GetPreviousMainCameraDepthStencilTextureSRVHandle());
	gpuCbvSrvUavDescriptorHeap_->BindToCompute(1, world_->GetHiZTextureUAVHandle());

	// リソースバリアの遷移
	Resource *depthStencilTexture = device_->GetPreviousMainCameraDepthStencilTexture();
	Resource *hiZTexture = world_->GetHiZTexture();
	depthStencilTexture->TransitionBarrier(D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
	hiZTexture->TransitionBarrier(D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, 0);

	// 実行
	uint32_t groupsX = (static_cast<uint32_t>(viewportWidth) + 7) / 8;
	uint32_t groupsY = (static_cast<uint32_t>(viewportHeight) + 7) / 8;
	commandList_->Dispatch(groupsX, groupsY, 1);

	// UAVバリアの設定
	hiZTexture->UAVBarrier();

	// リソースバリアの遷移
	hiZTexture->TransitionBarrier(D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, 0);
	depthStencilTexture->TransitionBarrier(D3D12_RESOURCE_STATE_COPY_DEST);
}

void Renderer::GenerateHiZMipMap() {
	// RootSignatureとPipelineStateの設定
	commandList_->SetComputeRootSignature(generateHiZMipMapRootSignature_);
	commandList_->SetPipelineState(generateHiZMipMapPipelineState_.Get());

	// HiZテクスチャの取得
	Resource *hiZTexture = world_->GetHiZTexture();

	// ミップマップレベルごとに処理を実行
	uint32_t mipLevels = world_->GetMipLevels();
	for (uint32_t level = 0; level < mipLevels - 1; level++) {
		// ミップマップレベルのリソースバリアの遷移
		hiZTexture->TransitionBarrier(D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, level + 1);

		// リソースバインディング
		gpuCbvSrvUavDescriptorHeap_->BindToCompute(0, world_->GetHiZMipMapReadHandle(level));
		gpuCbvSrvUavDescriptorHeap_->BindToCompute(1, world_->GetHiZMipMapWriteHandle(level));

		// ミップマップレベルに応じたグループ数を計算
		uint32_t width = std::max(static_cast<uint32_t>(device_->GetViewport().Width) >> level, 1u);
		uint32_t height = std::max(static_cast<uint32_t>(device_->GetViewport().Height) >> level, 1u);
		uint32_t groupsX = (width + 7) / 8;
		uint32_t groupsY = (height + 7) / 8;

		// ミップマップ生成の実行
		commandList_->Dispatch(groupsX, groupsY, 1);

		// UAVバリアの設定
		hiZTexture->UAVBarrier();

		// ミップマップレベルのリソースバリアの遷移
		hiZTexture->TransitionBarrier(D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, level + 1);
	}
}

void Renderer::ClearIndirectCommandStates() {
	uint32_t meshCount = gpuDataPools_->drawMeshDataPool->GetCount();
	if (meshCount < 1) {
		return;
	}

	// RootSignatureとPipelineStateの設定
	commandList_->SetComputeRootSignature(clearIndirectCommandStatesRootSignature_);
	commandList_->SetPipelineState(clearIndirectCommandStatesPipelineState_.Get());

	// リソースバインディング
	commandList_->SetComputeRoot32BitConstants(0, 1, &meshCount, 0);
	gpuCbvSrvUavDescriptorHeap_->BindToCompute(1, world_->GetIndirectCommandStateUAVHandle());

	// リソースバリアの遷移
	world_->GetIndirectCommandStateBuffer()->TransitionBarrier(D3D12_RESOURCE_STATE_UNORDERED_ACCESS);

	// 実行
	commandList_->Dispatch((meshCount + 63) / 64, 1, 1);

	// UAVバリアの設定
	world_->GetIndirectCommandStateBuffer()->UAVBarrier();
}

void Renderer::MeshCulling() {
	// メッシュカリングの実行前にUAVを遷移する
	world_->GetCommandCounterBuffer()->TransitionBarrier(D3D12_RESOURCE_STATE_UNORDERED_ACCESS);

	// メッシュカリングの実行前にカウンタをクリアする
	UINT clearValues[4] = { 0, 0, 0, 0 };
	commandList_->ClearUnorderedAccessViewUint(
		gpuCbvSrvUavDescriptorHeap_->GetGPUDescriptorHandle(world_->GetCommandCounterHandle()),
		cpuCbvSrvUavDescriptorHeap_->GetCPUDescriptorHandle(world_->GetCommandCounterHandle()),
		world_->GetCommandCounterBuffer()->GetResource(),
		clearValues,
		0,
		nullptr
	);

	// UAVバリアの設定
	world_->GetCommandCounterBuffer()->UAVBarrier();

	CullingConstantsData cullingConstantsData = world_->GetCullingConstantsData();
	cullingConstantsData.objectCount = gpuDataPools_->cullingObjectDataPool->GetCount();
	if (cullingConstantsData.objectCount < 1) {
		return;
	}

	// RootSignatureとPipelineStateの設定
	commandList_->SetComputeRootSignature(meshCullingRootSignature_);
	commandList_->SetPipelineState(meshCullingPipelineState_.Get());

	// リソースバインディング
	commandList_->SetComputeRoot32BitConstants(0, sizeof(CullingConstantsData) / sizeof(uint32_t), &cullingConstantsData, 0);
	world_->GetConstantBuffer(ConstantBufferType::kFrustum)->BindToCompute(1, 0);
	world_->GetConstantBuffer(ConstantBufferType::kPerView)->BindToCompute(2, 1);
	world_->GetConstantBuffer(ConstantBufferType::kCameraPosition)->BindToCompute(3, 0);
	gpuCbvSrvUavDescriptorHeap_->BindToCompute(4, gpuDataPools_->cullingObjectDataPool->GetSrvHandle());
	gpuCbvSrvUavDescriptorHeap_->BindToCompute(5, world_->GetAABBSRVHandle());
	gpuCbvSrvUavDescriptorHeap_->BindToCompute(6, gpuDataPools_->drawMeshDataPool->GetSrvHandle());
	gpuCbvSrvUavDescriptorHeap_->BindToCompute(7, world_->GetHiZTextureSRVHandle());
	gpuCbvSrvUavDescriptorHeap_->BindToCompute(8, world_->GetObjectStateUAVHandle());
	gpuCbvSrvUavDescriptorHeap_->BindToCompute(9, world_->GetIndirectCommandStateUAVHandle());
	gpuCbvSrvUavDescriptorHeap_->BindToCompute(10, world_->GetProcessedCommandHandle());
	gpuCbvSrvUavDescriptorHeap_->BindToCompute(11, world_->GetCommandCounterHandle());

	// メッシュカリングの実行前にUAVを遷移する
	world_->GetProcessedCommandBuffer()->TransitionBarrier(D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
	world_->GetObjectStateBuffer()->TransitionBarrier(D3D12_RESOURCE_STATE_UNORDERED_ACCESS);

	// メッシュカリングの実行
	uint32_t dispatchCount = (cullingConstantsData.objectCount + 63) / 64;
	commandList_->Dispatch(dispatchCount, 1, 1);

	// UAVバリアの設定
	world_->GetProcessedCommandBuffer()->UAVBarrier();
	world_->GetIndirectCommandStateBuffer()->UAVBarrier();
	world_->GetObjectStateBuffer()->UAVBarrier();
	world_->GetCommandCounterBuffer()->UAVBarrier();
}

void Renderer::CalculateInstanceOffset() {
	// RootSignatureとPipelineStateの設定
	commandList_->SetComputeRootSignature(calculateInstanceOffsetRootSignature_);
	commandList_->SetPipelineState(calculateInstanceOffsetPipelineState_.Get());

	// リソースバインディング
	uint32_t meshCount = gpuDataPools_->drawMeshDataPool->GetCount();
	commandList_->SetComputeRoot32BitConstants(0, 1, &meshCount, 0);
	gpuCbvSrvUavDescriptorHeap_->BindToCompute(1, world_->GetIndirectCommandStateUAVHandle());

	// 実行
	commandList_->Dispatch(1, 1, 1);

	// UAVバリアの設定
	world_->GetIndirectCommandStateBuffer()->UAVBarrier();
}

void Renderer::SetInstanceCount() {
	uint32_t meshCount = gpuDataPools_->drawMeshDataPool->GetCount();
	if (meshCount < 1) {
		return;
	}

	// RootSignatureとPipelineStateの設定
	commandList_->SetComputeRootSignature(setInstanceCountRootSignature_);
	commandList_->SetPipelineState(setInstanceCountPipelineState_.Get());

	// リソースバインディング
	commandList_->SetComputeRoot32BitConstants(0, 1, &meshCount, 0);
	gpuCbvSrvUavDescriptorHeap_->BindToCompute(1, world_->GetIndirectCommandStateSRVHandle());
	gpuCbvSrvUavDescriptorHeap_->BindToCompute(2, world_->GetProcessedCommandHandle());

	// リソースバリアの遷移
	world_->GetIndirectCommandStateBuffer()->TransitionBarrier(D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);

	// 実行
	uint32_t dispatchCount = (meshCount + 63) / 64;
	commandList_->Dispatch(dispatchCount, 1, 1);
}

void Renderer::SetInstanceIndex() {
	uint32_t objectCount = gpuDataPools_->cullingObjectDataPool->GetCount();
	if (objectCount < 1) {
		return;
	}

	// RootSignatureとPipelineStateの設定
	commandList_->SetComputeRootSignature(setInstanceIndexRootSignature_);
	commandList_->SetPipelineState(setInstanceIndexPipelineState_.Get());

	// リソースバインディング
	commandList_->SetComputeRoot32BitConstants(0, 1, &objectCount, 0);
	gpuCbvSrvUavDescriptorHeap_->BindToCompute(1, world_->GetObjectStateSRVHandle());
	gpuCbvSrvUavDescriptorHeap_->BindToCompute(2, world_->GetIndirectCommandStateUAVHandle());
	gpuCbvSrvUavDescriptorHeap_->BindToCompute(3, world_->GetProcessedInstanceIndexUAVHandle());

	// リソースバリアの遷移
	world_->GetObjectStateBuffer()->TransitionBarrier(D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
	world_->GetIndirectCommandStateBuffer()->TransitionBarrier(D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
	world_->GetProcessedInstanceIndexBuffer()->TransitionBarrier(D3D12_RESOURCE_STATE_UNORDERED_ACCESS);

	// 実行
	uint32_t dispatchCount = (objectCount + 63) / 64;
	commandList_->Dispatch(dispatchCount, 1, 1);

	// UAVバリアの設定
	world_->GetProcessedInstanceIndexBuffer()->UAVBarrier();
}

void Renderer::Footprint() {
	// RootSignatureとPipelineStateの設定
	commandList_->SetComputeRootSignature(footprintRootSignature_);
	commandList_->SetPipelineState(footprintPipelineState_.Get());

	// リソースバインディング
	gpuCbvSrvUavDescriptorHeap_->BindToCompute(1, world_->GetStructuredBufferHandle(StructuredBufferType::kFootprint));
	uint32_t groupsZ = footprintManager_->GetCurrentIndex();
	footprintManager_->RemoveOnceFootprint();

	uint32_t footprintMapCounter = 0;
	registry_->ForEach<FootprintMap>([&](Entity entity, FootprintMap *footprintMap) {
		std::string textureFilePath;
		if (auto model = registry_->GetComponent<Model>(entity)) {
			ModelAsset *modelAsset = modelManager_->FindModel(model->name);
			if (modelAsset) {
				textureFilePath = modelAsset->modelData.materials.back().textureFilePath;
			}
		} else if (auto primitive = registry_->GetComponent<Primitive>(entity)) {
			textureFilePath = primitive->textureFilePath;
		}

		textureManager_->GetTextureResource(textureFilePath)->TransitionBarrier(D3D12_RESOURCE_STATE_UNORDERED_ACCESS);

		// ゲーム終了時はUAVをクリア
		if (isGameFinished_) {
			float clearColor[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
			commandList_->ClearUnorderedAccessViewFloat(
				gpuCbvSrvUavDescriptorHeap_->GetGPUDescriptorHandle(textureManager_->GetTextureWriteHandle(textureFilePath)),
				cpuCbvSrvUavDescriptorHeap_->GetCPUDescriptorHandle(textureManager_->GetTextureWriteHandle(textureFilePath)),
				textureManager_->GetTextureResource(textureFilePath)->GetResource(),
				clearColor,
				0,
				nullptr
			);
			isGameFinished_ = false;
		}

		// フットプリント用CBVを設定
		world_->GetConstantBuffer(ConstantBufferType::kFootprintMap)->BindToCompute(0, footprintMapCounter);
		gpuCbvSrvUavDescriptorHeap_->BindToCompute(2, textureManager_->GetTextureWriteHandle(textureFilePath));

		// ルートパラメータに基点座標を設定
		uint32_t groupsX = (static_cast<uint32_t>(textureManager_->GetResourceDesc(textureFilePath).Width) + 31) / 32;
		uint32_t groupsY = (static_cast<uint32_t>(textureManager_->GetResourceDesc(textureFilePath).Height) + 31) / 32;
		if (groupsZ > 0) {
			commandList_->Dispatch(groupsX, groupsY, groupsZ);
		} else {
			commandList_->Dispatch(groupsX, groupsY, 1);
		}

		// フットプリントマップテクスチャをSRVに遷移
		textureManager_->GetTextureResource(textureFilePath)->TransitionBarrier(D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
		footprintMapCounter++;
		}, exclude<Disabled>());
}

void Renderer::LoadResultMap() {
	// RootSignatureとPipelineStateの設定
	commandList_->SetComputeRootSignature(footprintMapRootSignature_);
	commandList_->SetPipelineState(footprintMapPipelineState_.Get());

	registry_->ForEach<FootprintMap>([&](Entity entity, FootprintMap *footprintMap) {
		std::string textureFilePath;
		if (auto model = registry_->GetComponent<Model>(entity)) {
			ModelAsset *modelAsset = modelManager_->FindModel(model->name);
			if (modelAsset) {
				textureFilePath = modelAsset->modelData.materials.back().textureFilePath;
			}
		} else if (auto primitive = registry_->GetComponent<Primitive>(entity)) {
			textureFilePath = primitive->textureFilePath;
		}

		// フットプリントマップテクスチャをSRVに遷移
		textureManager_->GetTextureResource(textureFilePath)->TransitionBarrier(D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);

		// フットプリント用CBVを設定
		gpuCbvSrvUavDescriptorHeap_->BindToCompute(0, textureManager_->GetTextureReadHandle(textureFilePath));
		gpuCbvSrvUavDescriptorHeap_->BindToCompute(1, world_->GetFootprintMapHandle());

		// ルートパラメータに基点座標を設定
		uint32_t groupsX = (static_cast<uint32_t>(textureManager_->GetResourceDesc(textureFilePath).Width) + 31) / 32;
		uint32_t groupsY = (static_cast<uint32_t>(textureManager_->GetResourceDesc(textureFilePath).Height) + 31) / 32;
		commandList_->Dispatch(groupsX, groupsY, 1);

		// フットプリントマップテクスチャをSRVに遷移
		textureManager_->GetTextureResource(textureFilePath)->TransitionBarrier(D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
		}, exclude<Disabled>());
}

void Renderer::RenderSceneView() {
#ifdef USE_IMGUI
	if (!isSceneViewVisible_) {
		return;
	}

	world_->GetSceneRenderTexture()->TransitionBarrier(D3D12_RESOURCE_STATE_RENDER_TARGET);

	bool isDebugCamera = false;
	registry_->ForEach<Camera, RenderingCamera>([&](Entity entity, Camera *camera, RenderingCamera *renderingCamera) {
		isDebugCamera = true;
		}, exclude<Disabled, MainCamera>());

	if (isDebugCamera) {
		// レンダーターゲットの設定
		SetupRenderTarget(world_->GetSceneRenderTextureRTVHandle(), device_->GetDebugCameraDepthStencilTextureDSVHandle());

		// ワールド描画
		RenderWorld(kDebugCameraIndex);

		// レイマーチング
		//Raymarching();

		// デバッグ描画
		DrawLine(kDebugCameraIndex);
	} else {
		// レンダーターゲットの設定
		SetupRenderTarget(world_->GetSceneRenderTextureRTVHandle(), device_->GetMainCameraDepthStencilTextureDSVHandle());

		// ワールド描画
		RenderWorld(kMainCameraIndex);

		// レイマーチング
		//Raymarching();

		// デバッグ描画
		DrawLine(kMainCameraIndex);
	}

	world_->GetSceneRenderTexture()->TransitionBarrier(D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
#endif // USE_IMGUI
}

void Renderer::RenderGameView() {
#ifdef USE_IMGUI
	if (!isGameViewVisible_) {
		return;
	}

	world_->GetPostEffectRenderTexture()->TransitionBarrier(D3D12_RESOURCE_STATE_RENDER_TARGET);

	// ゲームビューのレンダーターゲットの設定
	SetupRenderTarget(world_->GetGameRenderTextureRTVHandle(), device_->GetMainCameraDepthStencilTextureDSVHandle());

	// ワールド描画
	RenderWorld(kMainCameraIndex);

	// レイマーチング
	//Raymarching();

	// ポストエフェクトのレンダーターゲットの設定
	SetupRenderTarget(world_->GetPostEffectRenderTextureRTVHandle(), device_->GetMainCameraDepthStencilTextureDSVHandle(), false);

	// ポストエフェクトの描画
	CopyImage();

	world_->GetPostEffectRenderTexture()->TransitionBarrier(D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
#endif // USE_IMGUI
}

void Renderer::RenderRelease() {
	// ゲームビューのレンダーターゲットの設定
	SetupRenderTarget(world_->GetGameRenderTextureRTVHandle(), device_->GetMainCameraDepthStencilTextureDSVHandle());

	// ワールド描画
	RenderWorld(kMainCameraIndex);

	// スワップチェーンの設定
	device_->SetupSwapChain();

	// ポストエフェクトの描画
	CopyImage();
}

void Renderer::SetupRenderTarget(uint32_t rtvHandle, uint32_t dsvHandle, bool clearDepth) {
	DescriptorHeap *rtvDescriptorHeap = device_->GetRTVDescriptorHeap();
	DescriptorHeap *dsvDescriptorHeap = device_->GetDSVDescriptorHeap();
	D3D12_CPU_DESCRIPTOR_HANDLE rtvCPUHandle = rtvDescriptorHeap->GetCPUDescriptorHandle(rtvHandle);
	D3D12_CPU_DESCRIPTOR_HANDLE dsvCPUHandle = dsvDescriptorHeap->GetCPUDescriptorHandle(dsvHandle);

	// 描画先のRTVとDSVを設定する
	commandList_->OMSetRenderTargets(1, &rtvCPUHandle, false, &dsvCPUHandle);

	// 指定した色で画面全体をクリアする
	float clearColor[] = { 1.0f, 0.0f, 0.0f, 1.0f };
	commandList_->ClearRenderTargetView(rtvCPUHandle, clearColor, 0, nullptr);

	// 指定した深度で画面全体をクリアする
	if (clearDepth) {
		commandList_->ClearDepthStencilView(dsvCPUHandle, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);
	}

	// ビューポートとシザー矩形の設定
	D3D12_VIEWPORT viewport = device_->GetViewport();
	D3D12_RECT scissorRect = device_->GetScissorRect();
	commandList_->RSSetViewports(1, &viewport);			// ビューポートの設定
	commandList_->RSSetScissorRects(1, &scissorRect);	// シザー矩形の設定
}

void Renderer::RenderWorld(uint32_t cameraBufferLocationIndex) {
	DrawSkybox(cameraBufferLocationIndex);
	DrawMesh(cameraBufferLocationIndex);
	DrawParticle(cameraBufferLocationIndex);
	DrawSprite();
	DrawSoftBody(cameraBufferLocationIndex);
}

void Renderer::DrawMesh(uint32_t cameraBufferLocationIndex) {
	// 三角形のトポロジの設定
	commandList_->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// リソースの遷移バリアの設定
	world_->GetProcessedInstanceIndexBuffer()->TransitionBarrier(D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
	world_->GetProcessedCommandBuffer()->TransitionBarrier(D3D12_RESOURCE_STATE_INDIRECT_ARGUMENT);
	world_->GetCommandCounterBuffer()->TransitionBarrier(D3D12_RESOURCE_STATE_INDIRECT_ARGUMENT);

	// メッシュタイプごとに描画
	for (uint32_t i = 0; i < static_cast<uint32_t>(MeshType::kCountOfMeshType); i++) {
		std::string label = "Draw" + meshTypeNames[i];
		PIXBeginEvent(commandList_, pixColors[i], ConvertString(label).c_str());
		commandList_->SetGraphicsRootSignature(meshRenderConfig_[i].rootSignature);

		// メッシュの共通のCBV・SRVを設定
		world_->GetConstantBuffer(ConstantBufferType::kPerView)->BindToGraphics(0, cameraBufferLocationIndex);
		world_->GetConstantBuffer(ConstantBufferType::kCameraPosition)->BindToGraphics(2, 0);
		world_->GetConstantBuffer(ConstantBufferType::kDirectionalLight)->BindToGraphics(3, 0);
		LightData lightData = {
			.pointLightCount = static_cast<uint32_t>(registry_->GetComponentCount<PointLight>()),
			.spotLightCount = static_cast<uint32_t>(registry_->GetComponentCount<SpotLight>())
		};
		commandList_->SetGraphicsRoot32BitConstants(4, 2, &lightData, 0);
		gpuCbvSrvUavDescriptorHeap_->BindToGraphics(5, world_->GetProcessedInstanceIndexSRVHandle());
		gpuCbvSrvUavDescriptorHeap_->BindToGraphics(6, gpuDataPools_->instanceDataPool->GetSrvHandle());
		gpuCbvSrvUavDescriptorHeap_->BindToGraphics(7, gpuDataPools_->transformDataPool->GetSrvHandle());
		gpuCbvSrvUavDescriptorHeap_->BindToGraphics(8, gpuDataPools_->materialPool->GetSrvHandle());
		gpuCbvSrvUavDescriptorHeap_->BindToGraphics(9, gpuDataPools_->leafInfoPool->GetSrvHandle());
		gpuCbvSrvUavDescriptorHeap_->BindToGraphics(10, world_->GetStructuredBufferHandle(StructuredBufferType::kPointLight));
		gpuCbvSrvUavDescriptorHeap_->BindToGraphics(11, world_->GetStructuredBufferHandle(StructuredBufferType::kSpotLight));
		registry_->ForEach<Skybox>([&](Entity entity, Skybox *skybox) {
			gpuCbvSrvUavDescriptorHeap_->BindToGraphics(12, skybox->textureHandle);
			}, exclude<Disabled>());
		gpuCbvSrvUavDescriptorHeap_->BindToGraphics(13, 0);

		// ブレンドモードごとに描画
		for (uint32_t j = 0; j < static_cast<uint32_t>(BlendMode::kCountOfBlendMode); j++) {
			label = blendModeNames[j] + "Blend";
			PIXBeginEvent(commandList_, PIX_COLOR(255, 255, 255), ConvertString(label).c_str());
			commandList_->SetPipelineState(meshPipelineState_[i][j].Get());

			// メッシュの描画
			uint32_t queueIndex = i * static_cast<uint32_t>(BlendMode::kCountOfBlendMode) + j;
			commandList_->ExecuteIndirect(
				meshCommandSignature_[i].Get(),
				world_->GetMaxCommandPerQueue(),
				world_->GetProcessedCommandBuffer()->GetResource(),
				sizeof(IndirectCommand) * queueIndex * world_->GetMaxCommandPerQueue(),
				world_->GetCommandCounterBuffer()->GetResource(),
				sizeof(uint32_t) * queueIndex);
			PIXEndEvent(commandList_);
		}
		PIXEndEvent(commandList_);
	}
}

void Renderer::DrawParticle(uint32_t cameraBufferLocationIndex) {
	// メッシュタイプごとに描画
	for (size_t i = 0; i < static_cast<uint32_t>(MeshType::kCountOfMeshType); i++) {
		std::string label = "Draw" + meshTypeNames[i] + "Particle";
		PIXBeginEvent(commandList_, pixColors[i], ConvertString(label).c_str());

		// Particle用ルートシグネチャの設定
		commandList_->SetGraphicsRootSignature(meshParticleRenderConfig_[i].rootSignature);

		// ビュー単位データのCBVを設定
		world_->GetConstantBuffer(ConstantBufferType::kPerView)->BindToGraphics(0, cameraBufferLocationIndex);

		// パーティクルのテクスチャのSRVを設定
		gpuCbvSrvUavDescriptorHeap_->BindToGraphics(3, 0);

		// ブレンドモードごとに描画
		for (size_t j = 0; j < static_cast<uint32_t>(BlendMode::kCountOfBlendMode); j++) {
			label = blendModeNames[j] + "Blend";
			PIXBeginEvent(commandList_, PIX_COLOR(255, 255, 255), ConvertString(label).c_str());
			// MeshParticle用パイプラインステートの設定
			commandList_->SetPipelineState(meshParticlePipelineState_[i][j].Get());

			// MeshParticleの描画
			registry_->ForEach<MeshType, BlendMode, ParticleGroup>([&](Entity entity, MeshType *meshType, BlendMode *blendMode, ParticleGroup *particleGroup) {
				if (*meshType == static_cast<MeshType>(i) && *blendMode == static_cast<BlendMode>(j)) {
					commandList_->SetGraphicsRoot32BitConstant(1, particleGroup->textureHandle, 0);
					gpuCbvSrvUavDescriptorHeap_->BindToGraphics(2, particleGroup->srvHandle);
					meshManager_->Draw(particleGroup->meshName, ParticleManager::kMaxParticle);
				}
				}, exclude<Disabled>());
			PIXEndEvent(commandList_);
		}
		PIXEndEvent(commandList_);
	}
}

void Renderer::DrawSprite() {
	// Object3d用ルートシグネチャの設定
	commandList_->SetGraphicsRootSignature(object3dRootSignature_);

	// 各ブレンドモードのスプライトの描画
	for (uint32_t i = 0; i < static_cast<uint32_t>(BlendMode::kCountOfBlendMode); i++) {
		// Sprite用パイプラインステートの設定
		commandList_->SetPipelineState(spritePipelineState_[i].Get());

		// スプライトの描画
		registry_->ForEach<BlendMode, Sprite>([&](Entity entity, BlendMode *blendMode, Sprite *sprite) {
			if (*blendMode == static_cast<BlendMode>(i)) {
				meshManager_->Draw(sprite->meshName, 1);
			}
			}, exclude<Disabled>());
	}
}

void Renderer::DrawSkybox(uint32_t cameraBufferLocationIndex) {
	// Skybox用ルートシグネチャの設定
	commandList_->SetGraphicsRootSignature(skyboxRootSignature_);

	// 三角形のトポロジの設定
	commandList_->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// Skybox用パイプラインステートの設定
	commandList_->SetPipelineState(skyboxPipelineState_.Get());

	// スカイボックスのCBVを設定
	world_->GetConstantBuffer(ConstantBufferType::kPerView)->BindToGraphics(1, cameraBufferLocationIndex);

	// スカイボックスの描画
	registry_->ForEach<Skybox>([&](Entity entity, Skybox *skybox) {
		world_->GetConstantBuffer(ConstantBufferType::kSkybox)->BindToGraphics(0, 0);
		gpuCbvSrvUavDescriptorHeap_->BindToGraphics(2, skybox->textureHandle);
		meshManager_->Draw(skybox->meshName, 1);
		}, exclude<Disabled>());
}

void Renderer::DrawSoftBody(uint32_t cameraBufferLocationIndex) {
	commandList_->SetGraphicsRootSignature(softBodyRootSignature_);

	commandList_->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	commandList_->SetPipelineState(softBodyPipelineState_.Get());

	world_->GetConstantBuffer(ConstantBufferType::kPerView)->BindToGraphics(0, cameraBufferLocationIndex);

	registry_->ForEach<Model, SoftBodyDataForCPU>([&](Entity entity, Model *model, SoftBodyDataForCPU *softBodyData) {
		ModelAsset *modelAsset = modelManager_->FindModel(model->name);
		if (modelAsset) {
			world_->GetConstantBuffer(ConstantBufferType::kSoftBodyData)->BindToGraphics(1, 0);
			meshManager_->Draw(modelAsset->modelData.meshes.back().meshName, 1);
		}
		}, exclude<Disabled>());
}

void Renderer::Raymarching() {
	// Raymarching用ルートシグネチャの設定
	commandList_->SetGraphicsRootSignature(raymarchingRootSignature_);

	// 三角形のトポロジの設定
	commandList_->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// Raymarching用パイプラインステートの設定
	commandList_->SetPipelineState(raymarchingPipelineState_.Get());

	// レイマーチングのCBVを設定
	world_->GetConstantBuffer(ConstantBufferType::kRaymarchData)->BindToGraphics(0, 0);
	world_->GetConstantBuffer(ConstantBufferType::kSdSceneData)->BindToGraphics(1, 0);
	gpuCbvSrvUavDescriptorHeap_->BindToGraphics(2, world_->GetStructuredBufferHandle(StructuredBufferType::kSdSphereData));
	gpuCbvSrvUavDescriptorHeap_->BindToGraphics(3, world_->GetStructuredBufferHandle(StructuredBufferType::kSdBoxData));

	// レイマーチング
	commandList_->DrawInstanced(3, 1, 0, 0);
}

void Renderer::CopyImage() {
	const PostEffect postEffect = world_->GetPostEffect();
	if (postEffect != currentPostEffect_) {
		ID3D12RootSignature *rootSignature = postEffectRootSignature_[static_cast<uint32_t>(postEffect)];
		ID3D12PipelineState *pipelineState = postEffectPipelineState_[static_cast<uint32_t>(postEffect)].Get();
		switch (postEffect) {
			case PostEffect::kNone:
				postEffectRenderer_ = std::make_unique<FullScreenEffect>(device_, world_, rootSignature, pipelineState);
				break;
			case PostEffect::kGrayscale:
				postEffectRenderer_ = std::make_unique<GrayscaleEffect>(device_, world_, rootSignature, pipelineState);
				break;
			case PostEffect::kVignette:
				postEffectRenderer_ = std::make_unique<VignetteEffect>(device_, world_, rootSignature, pipelineState);
				break;
			case PostEffect::kBoxFilter:
				postEffectRenderer_ = std::make_unique<BoxFilterEffect>(device_, world_, rootSignature, pipelineState);
				break;
			case PostEffect::kGaussianFilter:
				postEffectRenderer_ = std::make_unique<GaussianFilterEffect>(device_, world_, rootSignature, pipelineState);
				break;
			case PostEffect::kLuminanceBasedOutline:
				postEffectRenderer_ = std::make_unique<LuminanceBasedOutlineEffect>(device_, world_, rootSignature, pipelineState);
				break;
			case PostEffect::kDepthBasedOutline:
				postEffectRenderer_ = std::make_unique<DepthBasedOutlineEffect>(device_, world_, rootSignature, pipelineState);
				break;
			case PostEffect::kRadialBlur:
				postEffectRenderer_ = std::make_unique<RadialBlurEffect>(device_, world_, rootSignature, pipelineState);
				break;
			case PostEffect::kDissolve:
				postEffectRenderer_ = std::make_unique<DissolveEffect>(device_, world_, textureManager_, rootSignature, pipelineState);
				break;
			case PostEffect::kNoise:
				postEffectRenderer_ = std::make_unique<NoiseEffect>(device_, world_, rootSignature, pipelineState);
				break;
			case PostEffect::kCountOfPostEffect:
				break;
			default:
				break;
		}
		currentPostEffect_ = postEffect;
	}

	if (postEffectRenderer_) {
		postEffectRenderer_->Render();
	}
}

void Renderer::DrawLine(uint32_t cameraBufferLocationIndex) {
#ifdef DRAW_LINE
	// Line用ルートシグネチャの設定
	commandList_->SetGraphicsRootSignature(lineRootSignature_);

	// ラインのトポロジの設定
	commandList_->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_LINELIST);

	// Line用パイプラインステートの設定
	commandList_->SetPipelineState(linePipelineState_.Get());

	// ラインのビュープロジェクションのCBVを設定
	world_->GetConstantBuffer(ConstantBufferType::kPerView)->BindToGraphics(0, cameraBufferLocationIndex);

	// ラインのSRVを設定
	gpuCbvSrvUavDescriptorHeap_->BindToGraphics(1, world_->GetStructuredBufferHandle(StructuredBufferType::kLine));

	// ラインの描画
	uint32_t instanceCount = debugRenderer_->GetLineCount();
	if (instanceCount) {
		commandList_->DrawInstanced(2, instanceCount, 0, 0);
	}
#endif // DRAW_LINE
}
