#include "Player.h"
#include "EntityComponentSystem.h"
#include "EntityName.h"
#include "World.h"
#include "GPUDataIndexPool.h"
#include "Model.h"
#include "InstanceData.h"
#include "DrawMeshData.h"
#include "CullingObjectData.h"
#include "RigidBody.h"
#include "Footprint.h"
#include "SphereRenderer.h"
#include <cassert>

namespace {
	constexpr float kMiu = 0.5f;		// 摩擦係数
	constexpr float kGravity = -9.81f;	// 重力加速度
	constexpr float kMagnitude = 20.0f;	// 力の大きさ
	constexpr Vector3 kWorldUp = { 0.0f, 1.0f, 0.0f };	// ワールド座標系の上方向ベクトル
}

void Player::Initialize(Entity materialEntity) {
	DrawMeshDataSystem system{ registry_, modelManager_, meshManager_ };
	auto materialIndex = registry_->GetComponent<Index<MaterialForGPU>>(materialEntity);
	assert(materialIndex);

	const QuaternionTransform transform{ .translate = Vector3{ 0.0f, 1.0f, 0.0f } };
	const Model model{ .name = "sphere.obj" };
	ModelAsset *modelAsset = modelManager_->FindModel(model.name);
	if (!modelAsset || modelAsset->modelData.meshes.empty()) {
		throw std::runtime_error("Model mesh not found");
	}

	std::string meshName = modelAsset->modelData.meshes.back().meshName;
	const auto vertices = system.MakeVertexDataForAABB(meshName);
	const Range vertexRange = gpuDataPools_->vertexDataForAABBPool->Allocator(vertices);
	const Index<TransformData> transformIndex = gpuDataPools_->transformDataPool->Allocator(TransformSystem::QuaternionTransformToTransformData(transform, false));
	const InstanceDataForGPU instanceData{ .transformIndex = transformIndex.value, .materialIndex = materialIndex->value };
	const Index<InstanceDataForGPU> instanceDataIndex = gpuDataPools_->instanceDataPool->Allocator(instanceData);
	const Index<DrawMeshData> drawMeshDataIndex = gpuDataPools_->drawMeshDataPool->Allocator(system.MakeDrawMeshData(meshName));
	const Index<MeshInfoForAABB> meshInfoForAABBIndex = gpuDataPools_->meshInfoForAABBPool->Allocator(system.MakeMeshInfoForAABB(vertexRange, drawMeshDataIndex.value));
	const CullingObjectData cullingObjectData{
		.transform = transform,
		.cullingMeshData = { .meshType = MeshType::kModel, .blendMode = BlendMode::kBlendModeNone, .meshIndex = drawMeshDataIndex.value },
		.instanceIndex = instanceDataIndex.value,
		.useCulling = 1,
	};
	Index<CullingObjectData> cullingObjectDataIndex = gpuDataPools_->cullingObjectDataPool->Allocator(cullingObjectData);
	entity_ = registry_->GenerateEntity();
	registry_->AddComponent(entity_, EntityName{ .value = "Player" });
	registry_->AddComponent(entity_, transformIndex);
	registry_->AddComponent(entity_, instanceDataIndex);
	registry_->AddComponent(entity_, drawMeshDataIndex);
	registry_->AddComponent(entity_, meshInfoForAABBIndex);
	registry_->AddComponent(entity_, cullingObjectDataIndex);
	registry_->AddComponent(entity_, transform);
	registry_->AddComponent(entity_, RigidBody{ .radius = 1.0f });
	registry_->AddComponent(entity_, footprintManager_->CreateFootprint(entity_, { 1.0f, 1.0f, 1.0f, 1.0f }));
	registry_->AddComponent(entity_, Collision::Sphere{ .radius = 1.0f });
	registry_->AddComponent(entity_, SphereRenderer{});
}

void Player::Update(float deltaTime) {
	auto transform = registry_->GetComponent<QuaternionTransform>(entity_);
	auto rigidBody = registry_->GetComponent<RigidBody>(entity_);
	auto sphere = registry_->GetComponent<Collision::Sphere>(entity_);
	auto drawMeshDataIndex = registry_->GetComponent<Index<DrawMeshData>>(entity_);
	auto instanceDataIndex = registry_->GetComponent<Index<InstanceDataForGPU>>(entity_);
	if (!transform || !rigidBody || !sphere || !drawMeshDataIndex || !instanceDataIndex) {
		return;
	}
	
	// 摩擦力の計算
	Vector3 horizontalVelocity = rigidBody->velocity;
	horizontalVelocity.y = 0.0f;
	float horizontalSpeed = horizontalVelocity.length();
	if (horizontalSpeed > 0.0f && deltaTime > 0.0f) {
		float frictionMagnitude = -kMiu * rigidBody->mass * kGravity;
		float maxFrictionMagnitude = rigidBody->mass * horizontalSpeed / deltaTime;
		frictionMagnitude = std::min(frictionMagnitude, maxFrictionMagnitude);
		Vector3 frictionForce = -horizontalVelocity.normalized() * frictionMagnitude;
		rigidBody->force += frictionForce;
	}

	// 回転と球の中心位置の更新
	float angularSpeed = rigidBody->angularVelocity.length();
	if (angularSpeed > 0.0f) {
		Vector3 rotationAxis = rigidBody->angularVelocity.normalized();
		float rotationAngle = angularSpeed * deltaTime;
		Quaternion rotationDelta = Quaternion::MakeRotateAxisAngleQuaternion(rotationAxis, rotationAngle);
		transform->rotate = rotationDelta * transform->rotate;
		transform->rotate = transform->rotate.Normalize();
	}
	sphere->center = transform->translate;
	const CullingObjectData cullingObjectData{
		.transform = *transform,
		.cullingMeshData = { .meshType = MeshType::kModel, .blendMode = BlendMode::kBlendModeNone, .meshIndex = drawMeshDataIndex->value },
		.instanceIndex = instanceDataIndex->value,
		.useCulling = 1,
	};
	registry_->AddComponent(entity_, cullingObjectData);

	// プレイヤーの移動
	TransformSystem transformSystem{ registry_ };
	Vector3 forward = transformSystem.GetForward(cameraEntity_);
	forward.y = 0.0f;
	forward = forward.normalized();
	Vector3 right = kWorldUp.cross(forward);
	right = right.normalized();
	Vector3 move = right * move_.x + forward * move_.y;
	rigidBody->force += move.normalized() * kMagnitude;
}