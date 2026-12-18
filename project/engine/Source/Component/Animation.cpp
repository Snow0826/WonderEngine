#include "EntityComponentSystem.h"
#include "Model.h"
#include "Interpolation.h"

void AnimationSystem::Update(float deltaTime) {
	// アニメーション時間の更新
	registry_->ForEach<AnimationPlayer, Model>([&](Entity entity, AnimationPlayer *player, Model *model) {
		ModelAsset *modelAsset = modelManager_->FindModel(model->name);
		if (modelAsset) {
			const AnimationClip &animationClip = modelAsset->modelData.animations[player->animationIndex];
			player->currentTime += deltaTime * player->speed;
			if (player->isLoop) {
				player->currentTime = std::fmodf(player->currentTime, animationClip.duration);
			} else {
				player->currentTime = std::min(player->currentTime, animationClip.duration);
			}
		}
		});

	// アニメーションをルートノードに適用
	ApplyAnimationToRootNode();

	// アニメーションをスケルトンに適用
	ApplyAnimationToSkeleton();
}

void AnimationSystem::ApplyAnimationToRootNode() {
	registry_->ForEach<AnimationInterpolationMode, AnimationPlayer, Model>([&](Entity entity, AnimationInterpolationMode *mode, AnimationPlayer *player, Model *model) {
		// ノードアニメーションの適用
		ModelAsset *modelAsset = modelManager_->FindModel(model->name);
		if (modelAsset) {
			const AnimationClip &animationClip = modelAsset->modelData.animations[player->animationIndex];
			if (auto it = animationClip.nodeAnimations.find(modelAsset->modelData.rootNode.name); it != animationClip.nodeAnimations.end()) {
				const NodeAnimation &rootNodeAnimation = (*it).second;
				switch (*mode) {
					case AnimationInterpolationMode::Linear:
						if (!rootNodeAnimation.translate.keyframes.empty()) {
							modelAsset->modelData.rootNode.transform.translate = SampleLinearVector3(rootNodeAnimation.translate.keyframes, player->currentTime);
						}
						if (!rootNodeAnimation.rotate.keyframes.empty()) {
							modelAsset->modelData.rootNode.transform.rotate = SampleLinearQuaternion(rootNodeAnimation.rotate.keyframes, player->currentTime);
						}
						if (!rootNodeAnimation.scale.keyframes.empty()) {
							modelAsset->modelData.rootNode.transform.scale = SampleLinearVector3(rootNodeAnimation.scale.keyframes, player->currentTime);
						}
						break;
					case AnimationInterpolationMode::Step:
						if (!rootNodeAnimation.translate.keyframes.empty()) {
							modelAsset->modelData.rootNode.transform.translate = SampleStepVector3(rootNodeAnimation.translate.keyframes, player->currentTime);
						}
						if (!rootNodeAnimation.rotate.keyframes.empty()) {
							modelAsset->modelData.rootNode.transform.rotate = SampleStepQuaternion(rootNodeAnimation.rotate.keyframes, player->currentTime);
						}
						if (!rootNodeAnimation.scale.keyframes.empty()) {
							modelAsset->modelData.rootNode.transform.scale = SampleStepVector3(rootNodeAnimation.scale.keyframes, player->currentTime);
						}
						break;
					default:
						break;
				}
			}

			// ルートノードの変換が変更されたことを通知
			registry_->AddComponent(entity, DirtyTransformData{});
		}
		}, exclude<SkinMesh, Disabled>());
}

void AnimationSystem::ApplyAnimationToSkeleton() {
	registry_->ForEach<AnimationInterpolationMode, AnimationPlayer, Model, SkinMesh>([&](Entity entity, AnimationInterpolationMode *mode, AnimationPlayer *player, Model *model, SkinMesh *skinMesh) {
		// ノードアニメーションの適用
		ModelAsset *modelAsset = modelManager_->FindModel(model->name);
		if (modelAsset) {
			const AnimationClip &animationClip = modelAsset->modelData.animations[player->animationIndex];
			for (Joint &joint : modelAsset->modelData.skeleton.joints) {
				if (auto it = animationClip.nodeAnimations.find(joint.name); it != animationClip.nodeAnimations.end()) {
					const NodeAnimation &nodeAnimation = (*it).second;
					switch (*mode) {
						case AnimationInterpolationMode::Linear:
							if (!nodeAnimation.translate.keyframes.empty()) {
								joint.transform.translate = SampleLinearVector3(nodeAnimation.translate.keyframes, player->currentTime);
							}
							if (!nodeAnimation.rotate.keyframes.empty()) {
								joint.transform.rotate = SampleLinearQuaternion(nodeAnimation.rotate.keyframes, player->currentTime);
							}
							if (!nodeAnimation.scale.keyframes.empty()) {
								joint.transform.scale = SampleLinearVector3(nodeAnimation.scale.keyframes, player->currentTime);
							}
							break;
						case AnimationInterpolationMode::Step:
							if (!nodeAnimation.translate.keyframes.empty()) {
								joint.transform.translate = SampleStepVector3(nodeAnimation.translate.keyframes, player->currentTime);
							}
							if (!nodeAnimation.rotate.keyframes.empty()) {
								joint.transform.rotate = SampleStepQuaternion(nodeAnimation.rotate.keyframes, player->currentTime);
							}
							if (!nodeAnimation.scale.keyframes.empty()) {
								joint.transform.scale = SampleStepVector3(nodeAnimation.scale.keyframes, player->currentTime);
							}
							break;
						default:
							break;
					}
					continue;
				}
			}

			// スケルトンの更新
			ModelManager::UpdateSkeleton(modelAsset->modelData.skeleton);

			// スケルトンの変換が変更されたことを通知
			registry_->AddComponent(entity, DirtyTransformData{});
		}
		}, exclude<Disabled>());
}

Vector3 AnimationSystem::SampleLinearVector3(const std::vector<KeyFrameVector3> &keyframes, float time) {
	if (keyframes.empty()) {
		return Vector3{};
	}
	if (time <= keyframes.front().time) {
		return keyframes.front().value;
	}
	if (time >= keyframes.back().time) {
		return keyframes.back().value;
	}
	for (size_t i = 0; i < keyframes.size() - 1; ++i) {
		const KeyFrameVector3 &kf0 = keyframes[i];
		const KeyFrameVector3 &kf1 = keyframes[i + 1];
		if (time >= kf0.time && time <= kf1.time) {
			float t = (time - kf0.time) / (kf1.time - kf0.time);
			return Interpolation<Vector3>::Lerp(kf0.value, kf1.value, t);
		}
	}
	return keyframes.back().value;
}

Quaternion AnimationSystem::SampleLinearQuaternion(const std::vector<KeyFrameQuaternion> &keyframes, float time) {
	if (keyframes.empty()) {
		return Quaternion::IdentityQuaternion();
	}
	if (time <= keyframes.front().time) {
		return keyframes.front().value;
	}
	if (time >= keyframes.back().time) {
		return keyframes.back().value;
	}
	for (size_t i = 0; i < keyframes.size() - 1; ++i) {
		const KeyFrameQuaternion &kf0 = keyframes[i];
		const KeyFrameQuaternion &kf1 = keyframes[i + 1];
		if (time >= kf0.time && time <= kf1.time) {
			float t = (time - kf0.time) / (kf1.time - kf0.time);
			return Quaternion::Slerp(kf0.value, kf1.value, t);
		}
	}
	return keyframes.back().value;
}

Vector3 AnimationSystem::SampleStepVector3(const std::vector<KeyFrameVector3> &keyframes, float time) {
	if (keyframes.empty()) {
		return Vector3{};
	}
	if (time <= keyframes.front().time) {
		return keyframes.front().value;
	}
	if (time >= keyframes.back().time) {
		return keyframes.back().value;
	}
	for (size_t i = 0; i < keyframes.size() - 1; ++i) {
		const KeyFrameVector3 &kf0 = keyframes[i];
		const KeyFrameVector3 &kf1 = keyframes[i + 1];
		if (time >= kf0.time && time <= kf1.time) {
			return kf0.value;
		}
	}
	return keyframes.back().value;
}

Quaternion AnimationSystem::SampleStepQuaternion(const std::vector<KeyFrameQuaternion> &keyframes, float time) {
	if (keyframes.empty()) {
		return Quaternion::IdentityQuaternion();
	}
	if (time <= keyframes.front().time) {
		return keyframes.front().value;
	}
	if (time >= keyframes.back().time) {
		return keyframes.back().value;
	}
	for (size_t i = 0; i < keyframes.size() - 1; ++i) {
		const KeyFrameQuaternion &kf0 = keyframes[i];
		const KeyFrameQuaternion &kf1 = keyframes[i + 1];
		if (time >= kf0.time && time <= kf1.time) {
			return kf0.value;
		}
	}
	return keyframes.back().value;
}