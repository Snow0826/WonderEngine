#include "Camera.h"
#include "EntityComponentSystem.h"
#include "Transform.h"

#ifdef USE_IMGUI
#include <imgui.h>
#endif // USE_IMGUI

PerViewData MakePerView(const Camera &camera, const CommonTransform &transform) {
	PerViewData perViewData;
	perViewData.view = transform.worldMatrix.inverse();
	perViewData.projection = MakePerspectiveFovMatrix(camera.fovY, camera.aspectRatio, camera.nearZ, camera.farZ);
	perViewData.billboard = MakeBillboardMatrix(transform.worldMatrix);
	return perViewData;
}

void CameraSystem::SwitchRenderingCamera(Entity cameraEntity) {
	// RenderingCameraコンポーネントを無効化
	registry_->ClearComponent<RenderingCamera>();

	// 指定されたカメラにRenderingCameraコンポーネントを有効化
	registry_->AddComponent(cameraEntity, RenderingCamera{});
}

void CameraInspector::Draw([[maybe_unused]] Entity entity) {
#ifdef USE_IMGUI
	if (ImGui::TreeNode("Camera")) {
		if (auto camera = registry_->GetComponent<Camera>(entity)) {
			ImGui::DragFloat("fovY", &camera->fovY, 0.01f, 1.0f, 179.0f);
			ImGui::DragFloat("aspectRatio", &camera->aspectRatio, 0.01f, 0.1f, 10.0f);
			ImGui::DragFloat("nearZ", &camera->nearZ, 0.01f, 0.01f, camera->farZ - 0.01f);
			ImGui::DragFloat("farZ", &camera->farZ, 0.1f, camera->nearZ + 0.1f, 1000.0f);

			if (ImGui::Button("Reset")) {
				*camera = Camera{};
			}
		}
		ImGui::TreePop();
	}
#endif // USE_IMGUI
}