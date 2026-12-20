#include "Transform.h"
#include "EntityComponentSystem.h"
#include "GPUDataIndexPool.h"

#ifdef USE_IMGUI
#include <imgui.h>
#include <ImGuizmo.h>
#endif // USE_IMGUI

void TransformSystem::Update() {
	registry_->ForEach<DirtyTransform>([&](Entity entity, DirtyTransform *dirtyTransform) {
		UpdateWorldMatrix(entity, MakeIdentity4x4());
		}, exclude<Disabled>());
}

void TransformSystem::TransferTransformData(GPUDataIndexPool<TransformData> &pool) {
	registry_->ForEach<TransformData, Index<TransformData>>([&](Entity entity, TransformData *transformData, Index<TransformData> *index) {
		pool.Update(*index, *transformData);
		}, exclude<Disabled>());
}

void TransformSystem::MarkDirty(Entity entity) {
	if (!registry_->HasComponent<DirtyTransform>(entity)) {
		registry_->AddComponent(entity, DirtyTransform{});
	}

	if (auto relationship = registry_->GetComponent<Relationship>(entity)) {
		for (Entity child : relationship->children) {
			MarkDirty(child);
		}
	}
}

bool TransformSystem::ManipulateTransform([[maybe_unused]] float *cameraView, [[maybe_unused]] float *cameraProjection, [[maybe_unused]] float *matrix) {
#ifdef USE_IMGUI
	static ImGuizmo::OPERATION currentGizmoOperation(ImGuizmo::ROTATE);
	static ImGuizmo::MODE currentGizmoMode(ImGuizmo::WORLD);
	if (ImGui::IsKeyPressed(ImGuiKey_T)) {
		currentGizmoOperation = ImGuizmo::TRANSLATE;
	}

	if (ImGui::IsKeyPressed(ImGuiKey_E)) {
		currentGizmoOperation = ImGuizmo::ROTATE;
	}

	if (ImGui::IsKeyPressed(ImGuiKey_R)) {
		currentGizmoOperation = ImGuizmo::SCALE;
	}

	if (ImGui::RadioButton("Translate", currentGizmoOperation == ImGuizmo::TRANSLATE)) {
		currentGizmoOperation = ImGuizmo::TRANSLATE;
	}
	ImGui::SameLine();

	if (ImGui::RadioButton("Rotate", currentGizmoOperation == ImGuizmo::ROTATE)) {
		currentGizmoOperation = ImGuizmo::ROTATE;
	}
	ImGui::SameLine();

	if (ImGui::RadioButton("Scale", currentGizmoOperation == ImGuizmo::SCALE)) {
		currentGizmoOperation = ImGuizmo::SCALE;
	}

	if (currentGizmoOperation != ImGuizmo::SCALE) {
		if (ImGui::RadioButton("Local", currentGizmoMode == ImGuizmo::LOCAL)) {
			currentGizmoMode = ImGuizmo::LOCAL;
		}
		ImGui::SameLine();
		if (ImGui::RadioButton("World", currentGizmoMode == ImGuizmo::WORLD)) {
			currentGizmoMode = ImGuizmo::WORLD;
		}
	}

	static bool useSnap(false);
	if (ImGui::IsKeyPressed(ImGuiKey_S)) {
		useSnap = !useSnap;
	}
	ImGui::Checkbox("##useSnap", &useSnap);
	ImGui::SameLine();
	static Vector3 snap;
	switch (currentGizmoOperation) {
		case ImGuizmo::TRANSLATE:
			ImGui::DragFloat3("Snap", &snap.x, 0.01f, std::numeric_limits<float>::lowest(), std::numeric_limits<float>::max());
			break;
		case ImGuizmo::ROTATE:
			ImGui::SliderAngle("AngleSnap", &snap.x);
			break;
		case ImGuizmo::SCALE:
			ImGui::DragFloat("ScaleSnap", &snap.x, 0.01f, std::numeric_limits<float>::lowest(), std::numeric_limits<float>::max());
			break;
		default:
			break;
	}
	ImGuizmo::Enable(true);
	ImGuizmo::SetDrawlist();
	return ImGuizmo::Manipulate(cameraView, cameraProjection, currentGizmoOperation, currentGizmoMode, matrix, nullptr, useSnap ? &snap.x : nullptr);
#endif // USE_IMGUI
}

Vector3 TransformSystem::GetRight(Entity entity) {
	Vector3 right;
	if (auto commonTransform = registry_->GetComponent<CommonTransform>(entity)) {
		right = { commonTransform->worldMatrix.m[0][0], commonTransform->worldMatrix.m[0][1], commonTransform->worldMatrix.m[0][2] };
	}
	return right.normalized();
}

Vector3 TransformSystem::GetUp(Entity entity) {
	Vector3 up;
	if (auto commonTransform = registry_->GetComponent<CommonTransform>(entity)) {
		up = { commonTransform->worldMatrix.m[1][0], commonTransform->worldMatrix.m[1][1], commonTransform->worldMatrix.m[1][2] };
	}
	return up.normalized();
}

Vector3 TransformSystem::GetForward(Entity entity) {
	Vector3 forward;
	if (auto commonTransform = registry_->GetComponent<CommonTransform>(entity)) {
		forward = { commonTransform->worldMatrix.m[2][0], commonTransform->worldMatrix.m[2][1], commonTransform->worldMatrix.m[2][2] };
	}
	return forward.normalized();
}

Vector3 TransformSystem::GetWorldPosition(Entity entity) {
	Vector3 worldPosition;
	if (auto commonTransform = registry_->GetComponent<CommonTransform>(entity)) {
		worldPosition = { commonTransform->worldMatrix.m[3][0], commonTransform->worldMatrix.m[3][1], commonTransform->worldMatrix.m[3][2] };
	}
	return worldPosition;
}

TransformData TransformSystem::EulerTransformToTransformData(const EulerTransform &eulerTransform, bool enableBillboard) {
	return TransformData{
		.transform = {
			.scale = eulerTransform.scale,
			.rotate = Quaternion::EulerToQuaternion(eulerTransform.rotate),
			.translate = eulerTransform.translate
		},
		.enableBillboard = enableBillboard ? 1u : 0u
	};;
}

TransformData TransformSystem::QuaternionTransformToTransformData(const QuaternionTransform &quaternionTransform, bool enableBillboard) {
	return TransformData{
		.transform = quaternionTransform,
		.enableBillboard = enableBillboard ? 1u : 0u
	};
}

void TransformSystem::UpdateWorldMatrix(Entity entity, const Matrix4x4 &parentWorldMatrix) {
	Matrix4x4 currentWorldMatrix = parentWorldMatrix;
	if (auto commonTransform = registry_->GetComponent<CommonTransform>(entity)) {
		if (auto eulerTransform = registry_->GetComponent<EulerTransform>(entity)) {
			// 回転行列の更新
			if (!eulerTransform->rotate.isZero()) {
				commonTransform->rotateMatrix = MakeRotateMatrix(eulerTransform->rotate);
			}

			// ピボット補正付きの変換
			Matrix4x4 toPivot = MakeTranslateMatrix(-commonTransform->pivot);
			Matrix4x4 srt = MakeAffineMatrix(eulerTransform->scale, commonTransform->rotateMatrix, eulerTransform->translate);
			Matrix4x4 fromPivot = MakeTranslateMatrix(commonTransform->pivot);
			Matrix4x4 local = toPivot * srt * fromPivot;
			commonTransform->worldMatrix = local * parentWorldMatrix;
			currentWorldMatrix = commonTransform->worldMatrix;
		} else if (auto quaternionTransform = registry_->GetComponent<QuaternionTransform>(entity)) {
			// 回転行列の更新
			if (quaternionTransform->rotate != Quaternion::IdentityQuaternion()) {
				commonTransform->rotateMatrix = quaternionTransform->rotate.MakeRotateMatrix();
			}

			// ピボット補正付きの変換
			Matrix4x4 toPivot = MakeTranslateMatrix(-commonTransform->pivot);
			Matrix4x4 srt = MakeAffineMatrix(quaternionTransform->scale, commonTransform->rotateMatrix, quaternionTransform->translate);
			Matrix4x4 fromPivot = MakeTranslateMatrix(commonTransform->pivot);
			Matrix4x4 local = toPivot * srt * fromPivot;
			commonTransform->worldMatrix = local * parentWorldMatrix;
			currentWorldMatrix = commonTransform->worldMatrix;
		}
	}

	// 子エンティティのワールド行列を更新
	if (auto relationship = registry_->GetComponent<Relationship>(entity)) {
		for (Entity child : relationship->children) {
			UpdateWorldMatrix(child, currentWorldMatrix);
		}
	}
}

void TransformInspector::DrawEulerTransform([[maybe_unused]] Entity entity) {
#ifdef USE_IMGUI
	if (auto eulerTransform = registry_->GetComponent<EulerTransform>(entity)) {
		if (ImGui::TreeNode("EulerTransform")) {
			bool edited = false;
			TransformSystem transformSystem{ registry_ };
			if (ImGui::DragFloat3("scale", &eulerTransform->scale.x, 0.01f, std::numeric_limits<float>::lowest(), std::numeric_limits<float>::max())) {
				transformSystem.MarkDirty(entity);
				edited = true;
			}

			if (ImGui::SliderAngle("rotateX", &eulerTransform->rotate.x)) {
				transformSystem.MarkDirty(entity);
				edited = true;
			}

			if (ImGui::SliderAngle("rotateY", &eulerTransform->rotate.y)) {
				transformSystem.MarkDirty(entity);
				edited = true;
			}

			if (ImGui::SliderAngle("rotateZ", &eulerTransform->rotate.z)) {
				transformSystem.MarkDirty(entity);
				edited = true;
			}

			if (ImGui::DragFloat3("translate", &eulerTransform->translate.x, 0.01f, std::numeric_limits<float>::lowest(), std::numeric_limits<float>::max())) {
				transformSystem.MarkDirty(entity);
				edited = true;
			}

			if (ImGui::Button("Reset")) {
				*eulerTransform = EulerTransform{};
				transformSystem.MarkDirty(entity);
				edited = true;
			}

			if (edited) {
				TransformData transformData = TransformSystem::EulerTransformToTransformData(*eulerTransform, registry_->HasComponent<EnableBillboard>(entity));
				registry_->AddComponent(entity, transformData);
			}
			ImGui::TreePop();
		}
	}
#endif // USE_IMGUI
}

void TransformInspector::DrawQuaternionTransform([[maybe_unused]] Entity entity) {
#ifdef USE_IMGUI
	if (auto quaternionTransform = registry_->GetComponent<QuaternionTransform>(entity)) {
		if (ImGui::TreeNode("QuaternionTransform")) {
			bool edited = false;
			TransformSystem transformSystem{ registry_ };
			if (ImGui::DragFloat3("scale", &quaternionTransform->scale.x, 0.01f, std::numeric_limits<float>::lowest(), std::numeric_limits<float>::max())) {
				transformSystem.MarkDirty(entity);
				edited = true;
			}

			if (ImGui::DragFloat4("rotate", &quaternionTransform->rotate.x, 0.01f, std::numeric_limits<float>::lowest(), std::numeric_limits<float>::max())) {
				transformSystem.MarkDirty(entity);
				edited = true;
			}

			if (ImGui::DragFloat3("translate", &quaternionTransform->translate.x, 0.01f, std::numeric_limits<float>::lowest(), std::numeric_limits<float>::max())) {
				transformSystem.MarkDirty(entity);
				edited = true;
			}

			if (ImGui::Button("Reset")) {
				*quaternionTransform = QuaternionTransform{};
				transformSystem.MarkDirty(entity);
				edited = true;
			}

			if (edited) {
				TransformData transformData = TransformSystem::QuaternionTransformToTransformData(*quaternionTransform, registry_->HasComponent<EnableBillboard>(entity));
				registry_->AddComponent(entity, transformData);
			}
			ImGui::TreePop();
		}
	}
#endif // USE_IMGUI
}

void TransformInspector::DrawCommonTransform([[maybe_unused]] Entity entity) {
#ifdef USE_IMGUI
	if (auto commonTransform = registry_->GetComponent<CommonTransform>(entity)) {
		if (ImGui::TreeNode("CommonTransform")) {
			TransformSystem transformSystem{ registry_ };
			if (ImGui::DragFloat3("pivot", &commonTransform->pivot.x, 0.01f, std::numeric_limits<float>::lowest(), std::numeric_limits<float>::max())) {
				transformSystem.MarkDirty(entity);
			}

			if (ImGui::TreeNode("RotateMatrix")) {
				for (size_t i = 0; i < 4; i++) {
					if (ImGui::DragFloat4(("Row " + std::to_string(i)).c_str(), &commonTransform->rotateMatrix.m[i][0], 0.001f, std::numeric_limits<float>::lowest(), std::numeric_limits<float>::max())) {
						transformSystem.MarkDirty(entity);
					}
				}
				ImGui::TreePop();
			}

			if (ImGui::TreeNode("WorldMatrix")) {
				for (size_t i = 0; i < 4; i++) {
					if (ImGui::DragFloat4(("Row " + std::to_string(i)).c_str(), &commonTransform->worldMatrix.m[i][0], 0.001f, std::numeric_limits<float>::lowest(), std::numeric_limits<float>::max())) {
						transformSystem.MarkDirty(entity);
					}
				}
				ImGui::TreePop();
			}

			if (ImGui::Button("Reset")) {
				*commonTransform = CommonTransform{};
				transformSystem.MarkDirty(entity);
			}
			ImGui::TreePop();
		}
	}
#endif // USE_IMGUI
}