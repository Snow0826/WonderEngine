#include "TreeSpeciesDatabase.h"
#include <array>

namespace {
	std::array<TreeConfig, static_cast<size_t>(TreeSpecies::Count)> treeConfigs = {
		TreeConfig{
			.species = TreeSpecies::Zelkova,
			.crown = {
				.center = { 0.0f, 10.0f, 0.0f },
				.radius = { 8.5f, 7.0f, 7.5f },
				.shape = CrownShape::Ellipsoid,
				.surfaceBias = 0.65f,
				.topBias = 0.3f,
				.upwardBias = 0.4f,
				.outwardBias = 0.8f
			},
			.leafCount = 5000,
			.tipLeafCount = 7,
			.branchLeafCount = 5,
			.minRadius = 0.054f,
			.gamma = 3.0f,
			.influenceRadius = 2.55f,
			.killRadius = 0.77f,
			.branchLength = 0.65f,
			.trunkHeight = 3.0f,
			.randomSeed = 0,
			.maxIterations = 180,
			.maxBranches = 10000
		},
		TreeConfig{
			.species = TreeSpecies::Kunugi,
			.crown = {
				.center = { 0.0f, 2.6f, 0.0f },
				.radius = { 9.0f, 6.5f, 8.5f },
				.shape = CrownShape::Dome,
				.surfaceBias = 0.55f,
				.topBias = 0.15f,
				.upwardBias = 0.22f,
				.outwardBias = 0.7f
			},
			.leafCount = 5000,
			.tipLeafCount = 6,
			.branchLeafCount = 4,
			.minRadius = 0.054f,
			.gamma = 2.6f,
			.influenceRadius = 3.06f,
			.killRadius = 0.92f,
			.branchLength = 0.61f,
			.trunkHeight = 2.6f,
			.randomSeed = 0,
			.maxIterations = 180,
			.maxBranches = 10000
		},
		TreeConfig{
			.species = TreeSpecies::Konara,
			.crown = {
				.center = { 0.0f, 2.8f, 0.0f },
				.radius = { 7.5f, 6.5f, 7.0f },
				.shape = CrownShape::Dome,
				.surfaceBias = 0.55f,
				.topBias = 0.2f,
				.upwardBias = 0.3f,
				.outwardBias = 0.68f
			},
			.leafCount = 5000,
			.tipLeafCount = 5,
			.branchLeafCount = 3,
			.minRadius = 0.054f,
			.gamma = 2.8f,
			.influenceRadius = 2.38f,
			.killRadius = 0.71f,
			.branchLength = 0.68f,
			.trunkHeight = 2.8f,
			.randomSeed = 0,
			.maxIterations = 180,
			.maxBranches = 10000
		},
		TreeConfig{
			.species = TreeSpecies::Beech,
			.crown = {
				.center = { 0.0f, 11.2f, 0.0f },
				.radius = { 8.0f, 8.0f, 7.0f },
				.shape = CrownShape::Ellipsoid,
				.surfaceBias = 0.5f,
				.topBias = 0.24f,
				.upwardBias = 0.4f,
				.outwardBias = 0.55f
			},
			.leafCount = 5000,
			.tipLeafCount = 7,
			.branchLeafCount = 5,
			.minRadius = 0.054f,
			.gamma = 3.2f,
			.influenceRadius = 2.38f,
			.killRadius = 0.71f,
			.branchLength = 0.74f,
			.trunkHeight = 3.2f,
			.randomSeed = 0,
			.maxIterations = 180,
			.maxBranches = 10000
		},
		TreeConfig{
			.species = TreeSpecies::Cedar,
			.crown = {
				.center = { 0.0f, 17.0f, 0.0f },
				.radius = { 5.5f, 12.0f, 5.5f },
				.shape = CrownShape::Cone,
				.surfaceBias = 0.45f,
				.topBias = 0.25f,
				.upwardBias = 0.58f,
				.outwardBias = 0.42f
			},
			.leafCount = 5000,
			.tipLeafCount = 10,
			.branchLeafCount = 8,
			.minRadius = 0.054f,
			.gamma = 5.0f,
			.influenceRadius = 1.87f,
			.killRadius = 0.56f,
			.branchLength = 0.58f,
			.trunkHeight = 5.0f,
			.randomSeed = 0,
			.maxIterations = 180,
			.maxBranches = 10000
		},
		TreeConfig{
			.species = TreeSpecies::Pine,
			.crown = {
				.center = { 0.0f, 13.0f, 0.0f },
				.radius = { 8.0f, 9.0f, 7.0f },
				.shape = CrownShape::Cylinder,
				.surfaceBias = 0.65f,
				.topBias = 0.3f,
				.upwardBias = 0.35f,
				.outwardBias = 0.7f,
				.downwardBias = 0.05f
			},
			.leafCount = 5000,
			.tipLeafCount = 10,
			.branchLeafCount = 8,
			.minRadius = 0.054f,
			.gamma = 4.0f,
			.influenceRadius = 2.38f,
			.killRadius = 0.71f,
			.branchLength = 0.74f,
			.trunkHeight = 4.0f,
			.randomSeed = 0,
			.maxIterations = 180,
			.maxBranches = 10000
		},
		TreeConfig{
			.species = TreeSpecies::Willow,
			.crown = {
				.center = { 0.0f, 10.0f, 0.0f },
				.radius = { 9.0f, 7.0f, 8.0f },
				.shape = CrownShape::Vase,
				.surfaceBias = 0.65f,
				.topBias = 0.2f,
				.upwardBias = 0.3f,
				.outwardBias = 0.68f
			},
			.leafCount = 5000,
			.tipLeafCount = 22,
			.branchLeafCount = 19,
			.minRadius = 0.054f,
			.gamma = 2.8f,
			.influenceRadius = 2.38f,
			.killRadius = 0.71f,
			.branchLength = 0.68f,
			.trunkHeight = 3.0f,
			.randomSeed = 0,
			.maxIterations = 180,
			.maxBranches = 10000
		}
	};

	std::array<LeafInfoForCPU, static_cast<size_t>(TreeSpecies::Count)> leafInfos = {
		LeafInfoForCPU{
				.uvScaleX = 0.72f,
				.tipA = { 0.08f, 0.5f },
				.tipB = { 0.92f, 0.5f },
				.upperControlA = { 0.3f, 0.1f },
				.upperControlB = { 0.7f, 0.1f },
				.lowerControlA = { 0.3f, 0.9f },
				.lowerControlB = { 0.7f, 0.9f },
				.veinA = { 0.08f, 0.5f },
				.veinB = { 0.92f, 0.5f },
				.veinControlA = { 0.34f, 0.47f },
				.veinControlB = { 0.66f, 0.53f }
		},
		LeafInfoForCPU{
				.uvScaleX = 0.82f,
				.tipA = { 0.06f, 0.5f },
				.tipB = { 0.94f, 0.5f },
				.upperControlA = { 0.27f, 0.08f },
				.upperControlB = { 0.73f, 0.08f },
				.lowerControlA = { 0.27f, 0.92f },
				.lowerControlB = { 0.73f, 0.92f },
				.veinA = { 0.06f, 0.5f },
				.veinB = { 0.94f, 0.5f },
				.veinControlA = { 0.32f, 0.46f },
				.veinControlB = { 0.68f, 0.54f }
		},
		LeafInfoForCPU{
				.uvScaleX = 0.76f,
				.tipA = { 0.07f, 0.5f },
				.tipB = { 0.93f, 0.5f },
				.upperControlA = { 0.29f, 0.12f },
				.upperControlB = { 0.71f, 0.12f },
				.lowerControlA = { 0.29f, 0.88f },
				.lowerControlB = { 0.71f, 0.88f },
				.veinA = { 0.07f, 0.5f },
				.veinB = { 0.93f, 0.5f },
				.veinControlA = { 0.33f, 0.48f },
				.veinControlB = { 0.67f, 0.52f }
		},
		LeafInfoForCPU{
				.uvScaleX = 0.88f,
				.tipA = { 0.05f, 0.5f },
				.tipB = { 0.95f, 0.5f },
				.upperControlA = { 0.25f, 0.08f },
				.upperControlB = { 0.75f, 0.08f },
				.lowerControlA = { 0.25f, 0.92f },
				.lowerControlB = { 0.75f, 0.92f },
				.veinA = { 0.05f, 0.5f },
				.veinB = { 0.95f, 0.5f },
				.veinControlA = { 0.3f, 0.47f },
				.veinControlB = { 0.7f, 0.53f }
		},
		LeafInfoForCPU{
				.uvScaleX = 0.55f,
				.tipA = { 0.12f, 0.5f },
				.tipB = { 0.88f, 0.5f },
				.upperControlA = { 0.35f, 0.2f },
				.upperControlB = { 0.65f, 0.2f },
				.lowerControlA = { 0.35f, 0.8f },
				.lowerControlB = { 0.65f, 0.8f },
				.veinA = { 0.12f, 0.5f },
				.veinB = { 0.88f, 0.5f },
				.veinControlA = { 0.38f, 0.49f },
				.veinControlB = { 0.62f, 0.51f }
		},
		LeafInfoForCPU{
				.uvScaleX = 0.62f,
				.tipA = { 0.1f, 0.5f },
				.tipB = { 0.9f, 0.5f },
				.upperControlA = { 0.32f, 0.16f },
				.upperControlB = { 0.68f, 0.16f },
				.lowerControlA = { 0.32f, 0.84f },
				.lowerControlB = { 0.68f, 0.84f },
				.veinA = { 0.1f, 0.5f },
				.veinB = { 0.9f, 0.5f },
				.veinControlA = { 0.36f, 0.48f },
				.veinControlB = { 0.64f, 0.52f }
		},
		LeafInfoForCPU{
				.uvScaleX = 0.48f,
				.tipA = { 0.16f, 0.5f },
				.tipB = { 0.84f, 0.5f },
				.upperControlA = { 0.38f, 0.22f },
				.upperControlB = { 0.62f, 0.22f },
				.lowerControlA = { 0.38f, 0.78f },
				.lowerControlB = { 0.62f, 0.78f },
				.veinA = { 0.16f, 0.5f },
				.veinB = { 0.84f, 0.5f },
				.veinControlA = { 0.4f, 0.49f },
				.veinControlB = { 0.6f, 0.51f }
		},

	};
}

void GetTreeConfig(TreeConfig &config) {
	config = GetTreeConfig(config.species);
}

TreeConfig GetTreeConfig(TreeSpecies species) {
	return treeConfigs[static_cast<size_t>(species)];
}

LeafInfoForCPU GetLeafInfo(TreeSpecies species) {
	return leafInfos[static_cast<size_t>(species)];
}