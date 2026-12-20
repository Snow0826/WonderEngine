#include "RigidBody.h"
#include "EntityComponentSystem.h"
#include "Transform.h"
#include "Collision.h"

#ifdef USE_IMGUI
#include <imgui.h>
#endif // USE_IMGUI

void PhysicalSystem::Update(float deltaTime) {
	TransformSystem transformSystem{ registry_ };
	registry_->ForEach<RigidBody>([&](Entity entity, RigidBody *rigidBody) {
		// 力から加速度を計算
		Vector3 acceleration = rigidBody->force / rigidBody->mass;
		// 速度の更新
		rigidBody->velocity += acceleration * deltaTime;
		// 位置の更新
		if (auto eulerTransform = registry_->GetComponent<EulerTransform>(entity)) {
			eulerTransform->translate += rigidBody->velocity * deltaTime;
			transformSystem.MarkDirty(entity);
			TransformData transformData = TransformSystem::EulerTransformToTransformData(*eulerTransform, registry_->HasComponent<EnableBillboard>(entity));
			registry_->AddComponent(entity, transformData);
		} else if (auto quaternionTransform = registry_->GetComponent<QuaternionTransform>(entity)) {
			quaternionTransform->translate += rigidBody->velocity * deltaTime;
			transformSystem.MarkDirty(entity);
			TransformData transformData = TransformSystem::QuaternionTransformToTransformData(*quaternionTransform, registry_->HasComponent<EnableBillboard>(entity));
			registry_->AddComponent(entity, transformData);
		}

		Vector3 r = Vector3{ 0.0f, rigidBody->radius, 0.0f };	// 力の作用点ベクトル
		Vector3 torque = r.cross(rigidBody->force);				// トルクを計算
		if (!torque.isZero()) {
			Matrix3x3 inertiaTensor = MakeSphereInertiaTensor(rigidBody->mass, rigidBody->radius);	// 慣性テンソルを計算
			rigidBody->angularMomentum += torque * deltaTime;										// 角運動量を更新
			if (inertiaTensor.inverse(inertiaTensor)) {
				rigidBody->angularVelocity = inertiaTensor * rigidBody->angularMomentum;	// 角速度を計算
			}
		}

		// 力をリセット
		rigidBody->force = Vector3{ 0.0f, 0.0f, 0.0f };
		}, exclude<Disabled>());
}

void PhysicalSystem::Reflect(float deltaTime, Entity entityA, Entity entityB) {
	auto sphere = registry_->GetComponent<Collision::Sphere>(entityA);
	auto plane = registry_->GetComponent<Collision::Plane>(entityB);
	if (sphere && plane) {
		if (IsCollision(*sphere, *plane)) {
			// 貫通深度の計算
			float penetration = PenetrationDepth(*sphere, *plane);

			// 貫通していなければ何もしない
			if (penetration <= 0.0f) {
				return;
			}

			// 貫通を修正
			auto eulerTransform = registry_->GetComponent<EulerTransform>(entityA);
			auto quaternionTransform = registry_->GetComponent<QuaternionTransform>(entityA);
			if (eulerTransform) {
				eulerTransform->translate += plane->normal * penetration;
			} else if (quaternionTransform) {
				quaternionTransform->translate += plane->normal * penetration;
			}

			// 剛体の取得
			auto rigidBody = registry_->GetComponent<RigidBody>(entityA);
			if (!rigidBody) {
				return;
			}

			// 反射ベクトルの計算
			Vector3 closestPoint = ClosestPoint(sphere->center, *plane);
			Vector3 r = closestPoint - sphere->center;
			Vector3 velocity = rigidBody->velocity + rigidBody->angularVelocity.cross(r);
			float reflected = velocity.dot(plane->normal);

			// 速度と法線が同じ向きなら衝突応答しない
			if (reflected > 0.0f) {
				return;
			}

			constexpr float restitution = 0.5f; // 反発係数（0から1の範囲）
			rigidBody->velocity = velocity - (1.0f + restitution) * reflected * plane->normal;
		}
	}
}

void PhysicalSystem::ReflectImpulse(float deltaTime, Entity entityA, Entity entityB) {
	auto sphere = registry_->GetComponent<Collision::Sphere>(entityA);
	auto plane = registry_->GetComponent<Collision::Plane>(entityB);
	if (sphere && plane) {
		if (IsCollision(*sphere, *plane)) {
			// 貫通深度の計算
			float penetration = PenetrationDepth(*sphere, *plane);

			// 貫通していなければ何もしない
			if (penetration <= 0.0f) {
				return;
			}

			// 貫通を修正
			auto eulerTransform = registry_->GetComponent<EulerTransform>(entityA);
			auto quaternionTransform = registry_->GetComponent<QuaternionTransform>(entityA);
			if (eulerTransform) {
				eulerTransform->translate += plane->normal * penetration;
			} else if (quaternionTransform) {
				quaternionTransform->translate += plane->normal * penetration;
			}

			// 剛体の取得
			auto rigidBody = registry_->GetComponent<RigidBody>(entityA);
			if (!rigidBody) {
				return;
			}

			// 反射ベクトルの計算
			Vector3 closestPoint = ClosestPoint(sphere->center, *plane);
			Vector3 r = closestPoint - sphere->center;
			Vector3 velocity = rigidBody->velocity + rigidBody->angularVelocity.cross(r);
			float reflected = velocity.dot(plane->normal);

			// 速度と法線が同じ向きなら衝突応答しない
			if (reflected > 0.0f) {
				return;
			}

			constexpr float restitution = 0.5f; // 反発係数（0から1の範囲）
			Vector3 impulse = -(1.0f + restitution) * reflected * plane->normal * 60.0f;
			rigidBody->force += impulse;
		}
	}
}

Matrix3x3 PhysicalSystem::MakeSphereInertiaTensor(float mass, float radius) {
	Matrix3x3 inertiaTensor = MakeIdentity3x3();			// 単位行列で初期化
	float inertia = (2.0f / 5.0f) * mass * radius * radius;	// 球の慣性テンソル
	inertiaTensor *= inertia;								// 対角成分に慣性テンソルを設定
	return inertiaTensor;
}

Matrix3x3 PhysicalSystem::MakeBoxInertiaTensor(float mass, const Vector3 &size) {
	Matrix3x3 inertiaTensor = MakeIdentity3x3();				// 単位行列で初期化
	inertiaTensor.m[0][0] = size.y * size.y + size.z * size.z;	// x軸の慣性テンソル
	inertiaTensor.m[1][1] = size.x * size.x + size.z * size.z;	// y軸の慣性テンソル
	inertiaTensor.m[2][2] = size.x * size.x + size.y * size.y;	// z軸の慣性テンソル
	inertiaTensor *= (1.0f / 12.0f) * mass;						// 質量を掛ける
	return inertiaTensor;
}

void RigidBodyInspector::Draw([[maybe_unused]] Entity entity) {
#ifdef USE_IMGUI
	if (ImGui::TreeNode("RigidBody")) {
		if (auto rigidBody = registry_->GetComponent<RigidBody>(entity)) {
			ImGui::DragFloat3("Force", &rigidBody->force.x, 0.1f, std::numeric_limits<float>::lowest(), std::numeric_limits<float>::max());
			ImGui::DragFloat3("Velocity", &rigidBody->velocity.x, 0.1f, std::numeric_limits<float>::lowest(), std::numeric_limits<float>::max());
			ImGui::DragFloat3("AngularMomentum", &rigidBody->angularMomentum.x, 0.1f, std::numeric_limits<float>::lowest(), std::numeric_limits<float>::max());
			ImGui::DragFloat3("AngularVelocity", &rigidBody->angularVelocity.x, 0.1f, std::numeric_limits<float>::lowest(), std::numeric_limits<float>::max());
			ImGui::DragFloat("Mass", &rigidBody->mass, 0.1f, 0.01f, std::numeric_limits<float>::max());
			ImGui::DragFloat("Radius", &rigidBody->radius, 0.1f, 0.01f, std::numeric_limits<float>::max());

			if (ImGui::Button("Reset")) {
				*rigidBody = RigidBody{};
			}
		}
		ImGui::TreePop();
	}
#endif // USE_IMGUI
}