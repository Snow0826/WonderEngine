#include "Player.h"
#include "EntityComponentSystem.h"
#include "World.h"
#include "GPUDataPool.h"
#include "Model.h"
#include "InstanceData.h"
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

void Player::Initialize(uint32_t materialEntity) {
	auto materialIndex = registry_->GetComponent<Index<Material>>(materialEntity);
	assert(materialIndex);

	QuaternionTransform transform{ .translate = Vector3{ 0.0f, 1.0f, 0.0f } };
	Index<TransformData> transformIndex = gpuDataPools_->transformDataPool->Allocator(TransformSystem::QuaternionTransformToTransformData(transform, false));
	InstanceData instanceData{ .transformIndex = transformIndex.value, .materialIndex = materialIndex->value };
	entity_ = registry_->GenerateEntity();
	registry_->AddComponent(entity_, Name{ .value = "Player" });
	registry_->AddComponent(entity_, MeshType::kModel);
	registry_->AddComponent(entity_, BlendMode::kBlendModeNone);
	registry_->AddComponent(entity_, DirtyIndirectCommandData{});
	registry_->AddComponent(entity_, transform);
	registry_->AddComponent(entity_, transformIndex);
	registry_->AddComponent(entity_, instanceData);
	registry_->AddComponent(entity_, gpuDataPools_->instanceDataPool->Allocator(instanceData));
	registry_->AddComponent(entity_, Model{ .name = "sphere.obj" });
	registry_->AddComponent(entity_, RigidBody{ .radius = 1.0f });
	registry_->AddComponent(entity_, footprintManager_->CreateFootprint(entity_, { 1.0f, 1.0f, 1.0f, 1.0f }));
	registry_->AddComponent(entity_, Collision::Sphere{ .radius = 1.0f });
	registry_->AddComponent(entity_, SphereRenderer{});
}

void Player::Update(float deltaTime) {
	auto transform = registry_->GetComponent<QuaternionTransform>(entity_);
	auto rigidBody = registry_->GetComponent<RigidBody>(entity_);
	auto sphere = registry_->GetComponent<Collision::Sphere>(entity_);
	if (!transform || !rigidBody || !sphere) {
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