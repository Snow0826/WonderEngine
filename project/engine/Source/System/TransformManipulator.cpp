#include "TransformManipulator.h"
#include "EntityComponentSystem.h"
#include "Transform.h"
#include "Camera.h"
#include "SelectionContext.h"

#ifdef USE_IMGUI
#include <imgui.h>
#include <ImGuizmo.h>
#endif // USE_IMGUI

void TransformManipulator::Draw() {
#ifdef USE_IMGUI
	TransformSystem transformSystem{ registry_ };
	auto eulerTransform = registry_->GetComponent<EulerTransform>(selection_->selectedEntity);
	auto quaternionTransform = registry_->GetComponent<QuaternionTransform>(selection_->selectedEntity);
	if (!eulerTransform || !quaternionTransform) {
		return;
	}

	registry_->ForEach<Camera, CommonTransform, RenderingCamera>([&](Entity cameraEntity, Camera *camera, CommonTransform *cameraCommonTransform, RenderingCamera *renderingCamera) {
		// ビュープロジェクションデータの取得
		PerViewData PerViewData = MakePerView(*camera, *cameraCommonTransform);
		if (eulerTransform) {
			// EulerTransformの変換行列の操作
			Matrix4x4 worldMatrix = MakeAffineMatrix(eulerTransform->translate, eulerTransform->rotate, eulerTransform->scale);
			if (transformSystem.ManipulateTransform(&PerViewData.view.m[0][0], &PerViewData.projection.m[0][0], &worldMatrix.m[0][0])) {
				Vector3 rotate;
				ImGuizmo::DecomposeMatrixToComponents(&worldMatrix.m[0][0], &eulerTransform->translate.x, &rotate.x, &eulerTransform->scale.x);
				eulerTransform->rotate = rotate * (std::numbers::pi_v<float> / 180.0f);
				transformSystem.MarkDirty(selection_->selectedEntity);
				TransformData transformData = TransformSystem::EulerTransformToTransformData(*eulerTransform, registry_->HasComponent<EnableBillboard>(selection_->selectedEntity));
				registry_->AddComponent(selection_->selectedEntity, transformData);
			}
		} else if (quaternionTransform) {
			// QuaternionTransformの変換行列の操作
			Matrix4x4 worldMatrix = MakeAffineMatrix(quaternionTransform->translate, quaternionTransform->rotate, quaternionTransform->scale);
			if (transformSystem.ManipulateTransform(&PerViewData.view.m[0][0], &PerViewData.projection.m[0][0], &worldMatrix.m[0][0])) {
				Vector3 rotate;
				ImGuizmo::DecomposeMatrixToComponents(&worldMatrix.m[0][0], &quaternionTransform->translate.x, &rotate.x, &quaternionTransform->scale.x);
				quaternionTransform->rotate = Quaternion::EulerToQuaternion(rotate * (std::numbers::pi_v<float> / 180.0f));
				transformSystem.MarkDirty(selection_->selectedEntity);
				TransformData transformData = TransformSystem::QuaternionTransformToTransformData(*quaternionTransform, registry_->HasComponent<EnableBillboard>(selection_->selectedEntity));
				registry_->AddComponent(selection_->selectedEntity, transformData);
			}
		}
		}, exclude<Disabled>());

	bool isOver = ImGuizmo::IsOver();
	ImGui::Checkbox("IsOver", &isOver);
	bool isUsing = ImGuizmo::IsUsing();
	ImGui::Checkbox("IsUsing", &isUsing);
#endif // USE_IMGUI
}