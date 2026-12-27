#include "TreeGenerator.h"
#include "EntityManager.h"
#include "EntityComponentSystem.h"
#include "Primitive.h"
#include "Transform.h"
#include "Material.h"
#include "LeafInfo.h"
#include "InstanceData.h"
#include "Texture.h"
#include "TreeSpeciesDatabase.h"
#include "Interpolation.h"
#include "Random.h"
#include "Logger.h"
#include <numbers>

#ifdef USE_IMGUI
#include <imgui.h>
#endif // USE_IMGUI

Primitive TreeGenerator::Generate(const TreeConfig &tree) {
	branches_.clear();
	branchGrid_.clear();
	gridCellSize_ = tree.influenceRadius;
	GenerateLeaves(tree.crown, tree.leafCount, tree.randomSeed);
	GenerateRootBranch();
	GenerateTrunk(tree.trunkHeight, tree.branchLength);
	uint32_t noProgressCount = 0;
	size_t previousLeafCount = leaves_.size();
	uint32_t iteration = 0;
	while (!leaves_.empty() && (tree.maxIterations == 0 || iteration < tree.maxIterations) && (tree.maxBranches == 0 || branches_.size() < tree.maxBranches)) {
		++iteration;
		FindClosestBranch(tree.influenceRadius, tree.killRadius, tree.crown);
		GrowBranches(tree.branchLength, tree.maxBranches);
		RemoveLeaves();
		if (leaves_.size() == previousLeafCount) {
			noProgressCount++;
		} else {
			noProgressCount = 0;
			previousLeafCount = leaves_.size();
		}

		if (noProgressCount >= 60) {
			break;
		}
	}
	Logger::Log(*logStream_, "Number of branches: " + std::to_string(branches_.size()) + "\n");
	CalculateRadius(branches_.front().get(), tree);
	CreateBranchFrame();
	return primitiveGenerator_->CreateBranch("BranchMesh" + std::to_string(branchMeshCounter_++), CreateBranchMesh(), 2, 4, 1.0f, "Bark001_1K-JPG_Color.jpg");
}

QuaternionTransform TreeGenerator::GetLeafTransform(uint32_t branchIndex) {
	QuaternionTransform leafTransform;
	if (branchIndex >= branches_.size()) {
		return leafTransform;
	}

	const Vector3 worldUp = { 0.0f, 1.0f, 0.0f };
	const Branch *branch = branches_[branchIndex].get();
	const BranchFrame &branchFrame = branchFrames_[branchIndex];

	// 枝の経路上の点をランダムに選択
	float t = Random::Generate(0.3f, 1.0f);
	Vector3 leafPosition = branch->position;
	if (branch->parent) {
		leafPosition = Interpolation<Vector3>::Lerp(branch->parent->position, branch->position, t);
	}

	// 枝の周囲に葉を配置する方向
	float angle = Random::Generate(0.0f, 2.0f * std::numbers::pi_v<float>);

	// 葉の方向（枝の周囲の円周上の点）
	Vector3 leafDirection = (branchFrame.right * std::cos(angle) + branchFrame.up * std::sin(angle)).normalized();

	// 葉の傾き
	float tiltAngle = Random::Generate(-std::numbers::pi_v<float> / 6.0f, std::numbers::pi_v<float> / 6.0f);

	// 葉の長手方向
	Vector3 leafLongAxis = (leafDirection * std::cos(tiltAngle) + branchFrame.tangent * std::sin(tiltAngle)).normalized();

	// 葉の横方向
	Vector3 leafSide = leafLongAxis.cross(branchFrame.tangent).normalized();

	// 葉の表面法線
	Vector3 leafNormal = leafSide.cross(leafLongAxis).normalized();

	// 葉の位置と回転
	leafTransform.scale = { 0.2f, 0.2f, 0.2f };
	leafTransform.rotate = Quaternion::LookRotation(leafNormal, leafSide);
	leafTransform.translate = leafPosition + leafDirection * (branch->radius + 0.15f);
	return leafTransform;
}

uint32_t TreeGenerator::GetLeafCount(uint32_t branchIndex, TreeSpecies species) const {
	Branch *branch = branches_[branchIndex].get();
	if (branch->isTrunk) {
		return 0;
	}

	bool isTip = branch->children.empty();
	switch (species) {
		case TreeSpecies::Zelkova:
			return isTip ? 7 : 5;
		case TreeSpecies::Kunugi:
			return isTip ? 6 : 4;
		case TreeSpecies::Konara:
			return isTip ? 5 : 3;
		case TreeSpecies::Beech:
			return isTip ? 7 : 5;
		case TreeSpecies::Cedar:
			return isTip ? 10 : 8;
		case TreeSpecies::Pine:
			return isTip ? 10 : 8;
		case TreeSpecies::Willow:
			return isTip ? 22 : 19;
		default:
			break;
	}
	return 0;
}

void TreeGenerator::GenerateLeaves(const TreeCrown &crown, uint32_t leafCount, uint32_t randomSeed) {
	if (randomSeed == 0) {
		randomEngine_.seed(std::random_device{}());
	} else {
		randomEngine_.seed(randomSeed);
	}

	leaves_.clear();
	leaves_.reserve(leafCount);

	constexpr float surfaceThickness = 0.1f;
	constexpr uint32_t maxAttempts = 10000;
	for (uint32_t i = 0; i < leafCount; i++) {
		bool useSurface = Random::Generate(randomEngine_, 0.0f, 1.0f) < crown.surfaceBias;
		for (uint32_t attempt = 0; attempt < maxAttempts; ++attempt) {
			// 正規化座標で候補点を生成
			Vector3 point = Random::Generate(randomEngine_, Vector3{ -1.0f, -1.0f, -1.0f }, Vector3{ 1.0f, 1.0f, 1.0f });
			if (!IsInsideCrown(point, crown.shape)) {
				continue;
			}

			// 表面層に配置する点の判定
			if (useSurface && !IsNearCrownSurface(point, crown.shape, surfaceThickness)) {
				continue;
			}

			// 高さによる採用確率
			float t = (point.y + 1.0f) * 0.5f;
			float weight = 1.0f - crown.topBias * (1.0f - t);
			if (Random::Generate(randomEngine_, 0.0f, 1.0f) > weight) {
				continue;
			}

			Leaf leaf;
			leaf.position = crown.center + Vector3{ point.x * crown.radius.x, point.y * crown.radius.y, point.z * crown.radius.z };
			leaves_.emplace_back(leaf);
			break;
		}
	}
}

bool TreeGenerator::IsInsideCrown(const Vector3 &point, CrownShape shape) const {
	float x = point.x;
	float y = point.y;
	float z = point.z;
	if (y < -1.0f || y > 1.0f) {
		return false;
	}

	float t = (y + 1.0f) * 0.5f;
	float radial = std::sqrt(x * x + z * z);
	float envelope = 1.0f;
	switch (shape) {
		case CrownShape::Sphere:
		case CrownShape::Ellipsoid:
			envelope = x * x + y * y + z * z - 1.0f;
			break;
		case CrownShape::Dome:
			envelope = std::max(x * x + y * y + z * z - 1.0f, -y);
			break;
		case CrownShape::Cone:
			envelope = radial - (1.0f - t);
			break;
		case CrownShape::RoundedCone:
			envelope = radial - std::pow(1.0f - t, 0.65f);
			break;
		case CrownShape::Cylinder:
			envelope = std::max(radial - 1.0f, std::abs(y) - 1.0f);
			break;
		case CrownShape::Vase:
			envelope = radial - (0.12f + 0.88f * std::pow(t, 0.8f));
			break;
	}
	return envelope <= 0.0f;
}

bool TreeGenerator::IsNearCrownSurface(const Vector3 &point, CrownShape shape, float surfaceThickness) const {
	// 樹冠の内部に相似形を作る
	float innerScale = 1.0f - surfaceThickness;
	Vector3 innerCenter = { 0.0f, 0.0f, 0.0f };
	// Domeは上半分の楕円体なので内部に中心を置く
	if (shape == CrownShape::Dome) {
		innerCenter.y = 0.25f;
	}
	Vector3 innerPoint = innerCenter + (point - innerCenter) / innerScale;
	return IsInsideCrown(point, shape) && !IsInsideCrown(innerPoint, shape);
}

void TreeGenerator::GenerateRootBranch() {
	auto root = std::make_unique<Branch>();
	root->isTrunk = true;
	AddBranchToGrid(root.get());
	branches_.emplace_back(std::move(root));
}

void TreeGenerator::GenerateTrunk(float trunkHeight, float branchLength) {
	if (trunkHeight <= 0.0f || branchLength <= 0.0f) {
		return;
	}

	Branch *parent = branches_.front().get();
	uint32_t segmentCount = static_cast<uint32_t>(std::ceil(trunkHeight / branchLength));
	branches_.reserve(branches_.size() + segmentCount);
	for (uint32_t i = 0; i < segmentCount; ++i) {
		auto trunkSegment = std::make_unique<Branch>();
		trunkSegment->position = parent->position + trunkSegment->direction * branchLength;
		trunkSegment->parent = parent;
		trunkSegment->isTrunk = true;
		parent->children.emplace_back(trunkSegment.get());
		AddBranchToGrid(trunkSegment.get());
		parent = trunkSegment.get();
		branches_.emplace_back(std::move(trunkSegment));
	}
}

void TreeGenerator::FindClosestBranch(float influenceRadius, float killRadius, const TreeCrown &crown) {
	for (auto &branch : branches_) {
		branch->growDirection = { 0.0f, 0.0f, 0.0f };
		branch->growCount = 0;
	}

	const float killRadiusSquared = killRadius * killRadius;
	const float influenceRadiusSquared = influenceRadius * influenceRadius;
	for (auto &leaf : leaves_) {
		Branch *closestBranch = FindClosestBranchInGrid(leaf.position, influenceRadius, killRadius);
		if (!closestBranch) {
			continue;
		}

		Vector3 difference = leaf.position - closestBranch->position;
		float distanceSquared = difference.lengthSquare();

		if (distanceSquared < killRadiusSquared) {
			leaf.reached = true;
			continue;
		}

		if (distanceSquared > influenceRadiusSquared) {
			continue;
		}

		Vector3 radial = closestBranch->position - Vector3{ crown.center.x, closestBranch->position.y, crown.center.z };
		Vector3 biasedDirection = difference.normalized() + Vector3{ 0.0f, crown.upwardBias - crown.downwardBias, 0.0f } + radial.normalized() * crown.outwardBias;
		closestBranch->growDirection += biasedDirection.normalized();
		closestBranch->growCount++;
	}
}

Branch *TreeGenerator::FindClosestBranchInGrid(const Vector3 &position, float influenceRadius, float killRadius) {
	Branch *closestBranch = nullptr;
	float minDistanceSquared = std::numeric_limits<float>::max();
	GridCell centerCell = GetGridCell(position);
	float searchRadius = std::max(influenceRadius, killRadius);
	int32_t cellRange = static_cast<int32_t>(std::ceil(searchRadius / gridCellSize_));
	for (int32_t x = -cellRange; x <= cellRange; ++x) {
		for (int32_t y = -cellRange; y <= cellRange; ++y) {
			for (int32_t z = -cellRange; z <= cellRange; ++z) {
				GridCell cell = { centerCell.x + x, centerCell.y + y, centerCell.z + z };
				auto it = branchGrid_.find(cell);
				if (it == branchGrid_.end()) {
					continue;
				}

				for (Branch *branch : it->second) {
					Vector3 difference = position - branch->position;
					float distanceSquared = difference.lengthSquare();
					if (distanceSquared < minDistanceSquared) {
						closestBranch = branch;
						minDistanceSquared = distanceSquared;
					}
				}
			}
		}
	}
	return closestBranch;
}

void TreeGenerator::GrowBranches(float branchLength, uint32_t maxBranches) {
	std::vector<std::unique_ptr<Branch>> newBranches;
	for (const auto &branch : branches_) {
		if (maxBranches != 0 && branches_.size() + newBranches.size() >= maxBranches) {
			break;
		}

		if (branch->growCount == 0 || (branch->direction + branch->growDirection).lengthSquare() < std::numeric_limits<float>::epsilon()) {
			continue;
		}

		auto child = std::make_unique<Branch>();
		child->direction = (branch->direction + branch->growDirection).normalized();
		child->position = branch->position + child->direction * branchLength;
		if (HasDuplicateChild(branch.get(), child->position)) {
			continue;
		}

		child->parent = branch.get();
		branch->children.emplace_back(child.get());
		AddBranchToGrid(child.get());
		newBranches.emplace_back(std::move(child));
	}
	branches_.insert(branches_.end(), std::make_move_iterator(newBranches.begin()), std::make_move_iterator(newBranches.end()));
}

void TreeGenerator::RemoveLeaves() {
	leaves_.erase(std::remove_if(leaves_.begin(), leaves_.end(), [](const Leaf &leaf) { return leaf.reached; }), leaves_.end());
}

float TreeGenerator::CalculateRadius(Branch *branch, const TreeConfig &tree) {
	if (branch->children.empty()) {
		branch->radius = tree.minRadius;
		return branch->radius;
	}

	float sum = 0.0f;
	for (Branch *child : branch->children) {
		float radius = CalculateRadius(child, tree);
		sum += std::pow(radius, tree.gamma);
	}

	branch->radius = std::pow(sum, 1.0f / tree.gamma);
	return branch->radius;
}

GridCell TreeGenerator::GetGridCell(const Vector3 &position) const {
	return {
		static_cast<int32_t>(std::floor(position.x / gridCellSize_)),
		static_cast<int32_t>(std::floor(position.y / gridCellSize_)),
		static_cast<int32_t>(std::floor(position.z / gridCellSize_))
	};
}

void TreeGenerator::AddBranchToGrid(Branch *branch) {
	GridCell cell = GetGridCell(branch->position);
	branchGrid_[cell].emplace_back(branch);
}

bool TreeGenerator::HasDuplicateChild(const Branch *parent, const Vector3 &childPosition) const {
	for (const Branch *child : parent->children) {
		if ((child->position - childPosition).lengthSquare() < std::numeric_limits<float>::epsilon()) {
			return true;
		}
	}
	return false;
}

BranchMesh TreeGenerator::CreateBranchMesh() {
	BranchMesh result;
	if (branches_.empty()) {
		return result;
	}
	Branch *root = branches_.front().get();
	TraceBranchPath(root, nullptr, result);
	return result;
}

void TreeGenerator::TraceBranchPath(Branch *start, Branch *firstChild, BranchMesh &result) {
	BranchPath path;
	path.points.emplace_back(MakeBranchPathPoint(start));
	Branch *current = start;
	if (firstChild) {
		path.points.emplace_back(MakeBranchPathPoint(firstChild));
		current = firstChild;
	}

	// 子が1つしかない場合は、分岐点まで経路を伸ばす
	while (current->children.size() == 1) {
		current = current->children.front();
		path.points.emplace_back(MakeBranchPathPoint(current));
	}

	if (path.points.size() >= 2) {
		// 累積距離を計算する
		path.points[0].distance = 0.0f;
		for (size_t i = 0; i + 1 < path.points.size(); ++i) {
			const auto &p0 = path.points[i];
			const auto &p1 = path.points[i + 1];
			const float segmentLength = (p1.position - p0.position).length();
			const Vector3 tangent0 = p0.direction.normalized() * segmentLength;
			const Vector3 tangent1 = p1.direction.normalized() * segmentLength;
			path.points[i + 1].distance = p0.distance + ApproximateHermiteLength(p0.position, p1.position, tangent0, tangent1);
		}

		result.paths.emplace_back(std::move(path));
	}

	// 分岐点から先は子ごとに別の経路を作る
	for (Branch *child : current->children) {
		TraceBranchPath(current, child, result);
	}
}

BranchPathPoint TreeGenerator::MakeBranchPathPoint(const Branch *branch) {
	return  BranchPathPoint{ .position = branch->position, .direction = branch->direction, .radius = branch->radius, .distance = 0.0f };
}

float TreeGenerator::ApproximateHermiteLength(const Vector3 &startPosition, const Vector3 &endPosition, const Vector3 &startTangent, const Vector3 &endTangent, uint32_t samples) {
	if (samples == 0) {
		return (endPosition - startPosition).length();
	}

	Vector3 previous = Interpolation<Vector3>::Hermite(startPosition, endPosition, startTangent, endTangent, 0.0f);
	float length = 0.0f;
	for (uint32_t i = 1; i <= samples; ++i) {
		const float t = static_cast<float>(i) / static_cast<float>(samples);
		const Vector3 current = Interpolation<Vector3>::Hermite(startPosition, endPosition, startTangent, endTangent, t);
		length += (current - previous).length();
		previous = current;
	}
	return length;
}

void TreeGenerator::CreateBranchFrame() {
	branchFrames_.resize(branches_.size());
	std::unordered_map<const Branch *, uint32_t> branchIndices;
	for (uint32_t i = 0; i < branches_.size(); ++i) {
		branchIndices.emplace(branches_[i].get(), i);
	}

	for (uint32_t i = 0; i < branches_.size(); ++i) {
		const Branch *branch = branches_[i].get();
		if (branch->parent) {
			uint32_t parentIndex = branchIndices[branch->parent];
			branchFrames_[i] = TransportFrame(branchFrames_[parentIndex], branch->direction);
		} else {
			Vector3 branchDirection = branch->direction;
			// 最初の枝の方向がほぼ上方向の場合、右方向をX軸に設定する
			Vector3 worldUp = { 0.0f, 1.0f, 0.0f };
			if (std::abs(branchDirection.dot(worldUp)) > 0.99f) {
				worldUp = { 1.0f, 0.0f, 0.0f };
			}
			Vector3 branchRight = branchDirection.cross(worldUp).normalized();
			Vector3 branchUp = branchRight.cross(branchDirection).normalized();
			branchFrames_[i] = BranchFrame{ .tangent = branchDirection, .right = branchRight, .up = branchUp };
		}
	}
}

BranchFrame TreeGenerator::TransportFrame(const BranchFrame &previous, const Vector3 &tangent) {
	Vector3 t0 = previous.tangent;
	Vector3 t1 = tangent.normalized();
	Vector3 axis = t0.cross(t1);
	float sinAngle = axis.length();
	float cosAngle = std::clamp(t0.dot(t1), -1.0f, 1.0f);
	BranchFrame result;
	result.tangent = t1;
	if (sinAngle < 1e-6f) {
		if (cosAngle > 0.0f) {
			// ほぼ同じ方向の場合、前のフレームをそのまま使用
			result.right = previous.right;
			result.up = previous.up;
		} else {
			// ほぼ逆方向の場合、前のフレームの上を反転
			result.right = previous.right;
			result.up = -previous.up;
		}
	} else {
		// 回転軸を正規化して回転角を計算
		axis /= sinAngle;
		float angle = std::atan2(sinAngle, cosAngle);
		Quaternion rotation = Quaternion::MakeRotateAxisAngleQuaternion(axis, angle);
		result.right = rotation.RotateVector(previous.right);
		result.up = rotation.RotateVector(previous.up);
	}

	// 直交性を補正
	result.right = (result.right - result.tangent * result.right.dot(result.tangent)).normalized();
	result.up = result.right.cross(result.tangent).normalized();
	return result;
}

void TreeConfigInspector::Draw([[maybe_unused]] Entity entity) {
#ifdef USE_IMGUI
	if (ImGui::TreeNode("TreeConfig")) {
		if (auto treeConfig = registry_->GetComponent<TreeConfig>(entity)) {
			int32_t treeSpeciesIndex = static_cast<int32_t>(treeConfig->species);
			if (ImGui::Combo("TreeSpecies", &treeSpeciesIndex, "Zelkova\0Kunugi\0Konara\0Beech\0Cedar\0Pine\0Willow\0")) {
				treeConfig->species = static_cast<TreeSpecies>(treeSpeciesIndex);
				MakeTreeConfig(*treeConfig);
			}

			if (ImGui::TreeNode("Crown")) {
				ImGui::DragFloat3("Center", &treeConfig->crown.center.x, 0.01f, std::numeric_limits<float>::lowest(), std::numeric_limits<float>::max());
				ImGui::DragFloat3("Radius", &treeConfig->crown.radius.x, 0.01f, std::numeric_limits<float>::lowest(), std::numeric_limits<float>::max());
				int32_t shapeIndex = static_cast<int32_t>(treeConfig->crown.shape);
				if (ImGui::Combo("Shape", &shapeIndex, "Sphere\0Ellipsoid\0Dome\0Cone\0RoundedCone\0Cylinder\0Vase\0")) {
					treeConfig->crown.shape = static_cast<CrownShape>(shapeIndex);
				}
				ImGui::DragFloat("SurfaceBias", &treeConfig->crown.surfaceBias, 0.01f, 0.0f, 1.0f);
				ImGui::DragFloat("TopBias", &treeConfig->crown.topBias, 0.01f, 0.0f, 1.0f);
				ImGui::DragFloat("UpwardBias", &treeConfig->crown.upwardBias, 0.01f, 0.0f, 1.0f);
				ImGui::DragFloat("OutwardBias", &treeConfig->crown.outwardBias, 0.01f, 0.0f, 1.0f);
				ImGui::DragFloat("DownwardBias", &treeConfig->crown.downwardBias, 0.01f, 0.0f, 1.0f);
				ImGui::TreePop();
			}

			constexpr uint32_t minValue = 0;
			constexpr uint32_t maxValue = std::numeric_limits<uint32_t>::max();
			ImGui::DragScalar("LeafCount", ImGuiDataType_U32, &treeConfig->leafCount, 1, &minValue, &maxValue);
			ImGui::DragFloat("MinRadius", &treeConfig->minRadius, 0.01f, 0.0f, std::numeric_limits<float>::max());
			ImGui::DragFloat("Gamma", &treeConfig->gamma, 0.01f, 0.0f, std::numeric_limits<float>::max());
			ImGui::DragFloat("InfluenceRadius", &treeConfig->influenceRadius, 0.01f, 0.0f, std::numeric_limits<float>::max());
			ImGui::DragFloat("KillRadius", &treeConfig->killRadius, 0.01f, 0.0f, std::numeric_limits<float>::max());
			ImGui::DragFloat("BranchLength", &treeConfig->branchLength, 0.01f, 0.0f, std::numeric_limits<float>::max());
			ImGui::DragFloat("TrunkHeight", &treeConfig->trunkHeight, 0.01f, 0.0f, std::numeric_limits<float>::max());
			ImGui::DragScalar("RandomSeed", ImGuiDataType_U32, &treeConfig->randomSeed, 1, &minValue, &maxValue);
			ImGui::DragScalar("MaxIterations", ImGuiDataType_U32, &treeConfig->maxIterations, 1, &minValue, &maxValue);
			ImGui::DragScalar("MaxBranches", ImGuiDataType_U32, &treeConfig->maxBranches, 1, &minValue, &maxValue);

			if (ImGui::Button("Generate")) {
				const uint32_t kLeafPerBranch = 3;
				uint32_t textureHandle = textureManager_->GetTextureReadHandle("Bark001_1K-JPG_Color.jpg");
				MaterialForCPU material{ .textureHandle = textureHandle, .environmentCoefficient = 0.0f };
				Entity branchMaterialEntity = entityManager_->CreateMaterialEntity(material);
				textureHandle = textureManager_->GetTextureReadHandle("white8x8.png");
				material.textureHandle = textureHandle;
				Entity whiteMaterialEntity = entityManager_->CreateMaterialEntity(material);
				auto leafInfo = registry_->GetComponent<LeafInfoForCPU>(entity);
				Entity leafInfoEntity = entityManager_->CreateLeafInfoEntity(*leafInfo);
				const Primitive branchPrimitive = treeGenerator_->Generate(*treeConfig);
				const Primitive leafPrimitive = primitiveGenerator_->CreatePlane("LeafMesh", "white8x8.png");
				Entity branchPrimitiveEntity = entityManager_->CreatePrimitiveEntity(branchPrimitive);
				Entity leafPrimitiveEntity = entityManager_->CreatePrimitiveEntity(leafPrimitive);
				Entity leafOffsetEntity = std::numeric_limits<Entity>::max();
				uint32_t leafCount = 0;
				for (uint32_t i = 0; i < treeGenerator_->GetBranchCount(); i++) {
					for (uint32_t j = 0; j < treeGenerator_->GetLeafCount(i, treeConfig->species); j++) {
						Entity transformEntity = entityManager_->CreateQuaternionTransformEntity(treeGenerator_->GetLeafTransform(i));
						InstanceDataForCPU instanceData{ .transformEntity = transformEntity, .materialEntity = whiteMaterialEntity, .leafInfoEntity = leafInfoEntity };
						Entity instanceDataEntity = entityManager_->CreateInstanceDataEntity(instanceData);
						if (leafOffsetEntity == std::numeric_limits<Entity>::max()) {
							leafOffsetEntity = instanceDataEntity;
						}
						leafCount++;
					}
				}
				Entity treeTransformEntity = entityManager_->CreateQuaternionTransformEntity({});
				InstanceDataForCPU treeInstanceData{ .transformEntity = treeTransformEntity, .materialEntity = branchMaterialEntity };
				Entity treeInstanceDataEntity = entityManager_->CreateInstanceDataEntity(treeInstanceData);
				CullingObjectDataConfig config{
					.transform = {},
					.drawMeshDataEntity = branchPrimitiveEntity,
					.instanceDataEntity = treeInstanceDataEntity,
					.subObjectDrawMeshDataEntity = leafPrimitiveEntity,
					.subObjectInstanceDataEntity = leafOffsetEntity,
					.instanceCount = leafCount
				};
				Entity treeEntity = entityManager_->CreateTreeEntity(config);
			}
		}
		ImGui::TreePop();
	}
#endif // USE_IMGUI
}