#include "TreeSpeciesDatabase.h"

void MakeTreeConfig(TreeConfig &config) {
	config = MakeTreeConfig(config.species);
}

TreeConfig MakeTreeConfig(TreeSpecies species) {
	TreeConfig config;
	config.species = species;
	config.leafCount = 5000;
	config.randomSeed = 0;
	config.maxIterations = 180;
	config.maxBranches = 30000;

	switch (species) {
		case TreeSpecies::Zelkova:
			config.trunkHeight = 3.0f;
			config.crown.radius = { 8.5f, 7.0f, 7.5f };
			config.crown.shape = CrownShape::Ellipsoid;
			config.crown.surfaceBias = 0.65f;
			config.crown.topBias = 0.3f;
			config.crown.upwardBias = 0.4f;
			config.crown.outwardBias = 0.8f;
			config.influenceRadius = 2.55f;
			config.killRadius = 0.77f;
			config.branchLength = 0.65f;
			config.minRadius = 0.054f;
			config.gamma = 3.0f;
			break;
		case TreeSpecies::Kunugi:
			config.trunkHeight = 2.6f;
			config.crown.radius = { 9.0f, 6.5f, 8.5f };
			config.crown.shape = CrownShape::Dome;
			config.crown.surfaceBias = 0.55f;
			config.crown.topBias = 0.15f;
			config.crown.upwardBias = 0.22f;
			config.crown.outwardBias = 0.7f;
			config.influenceRadius = 3.06f;
			config.killRadius = 0.92f;
			config.branchLength = 0.61f;
			config.minRadius = 0.054f;
			config.gamma = 2.6f;
			break;
		case TreeSpecies::Konara:
			config.trunkHeight = 2.8f;
			config.crown.radius = { 7.5f, 6.5f, 7.0f };
			config.crown.shape = CrownShape::Dome;
			config.crown.surfaceBias = 0.55f;
			config.crown.topBias = 0.2f;
			config.crown.upwardBias = 0.3f;
			config.crown.outwardBias = 0.68f;
			config.influenceRadius = 2.38f;
			config.killRadius = 0.71f;
			config.branchLength = 0.68f;
			config.minRadius = 0.054f;
			config.gamma = 2.8f;
			break;
		case TreeSpecies::Beech:
			config.trunkHeight = 3.2f;
			config.crown.radius = { 8.0f, 8.0f, 7.0f };
			config.crown.shape = CrownShape::Ellipsoid;
			config.crown.surfaceBias = 0.5f;
			config.crown.topBias = 0.24f;
			config.crown.upwardBias = 0.4f;
			config.crown.outwardBias = 0.55f;
			config.influenceRadius = 2.38f;
			config.killRadius = 0.71f;
			config.branchLength = 0.74f;
			config.minRadius = 0.054f;
			config.gamma = 3.2f;
			break;
		case TreeSpecies::Cedar:
			config.trunkHeight = 5.0f;
			config.crown.radius = { 5.5f, 12.0f, 5.5f };
			config.crown.shape = CrownShape::Cone;
			config.crown.surfaceBias = 0.45f;
			config.crown.topBias = 0.25f;
			config.crown.upwardBias = 0.58f;
			config.crown.outwardBias = 0.42f;
			config.influenceRadius = 1.87f;
			config.killRadius = 0.56f;
			config.branchLength = 0.58f;
			config.minRadius = 0.054f;
			config.gamma = 5.0f;
			break;
		case TreeSpecies::Pine:
			config.trunkHeight = 4.0f;
			config.crown.radius = { 8.0f, 9.0f, 7.0f };
			config.crown.shape = CrownShape::Cylinder;
			config.crown.surfaceBias = 0.65f;
			config.crown.topBias = 0.3f;
			config.crown.upwardBias = 0.35f;
			config.crown.outwardBias = 0.7f;
			config.crown.downwardBias = 0.05f;
			config.influenceRadius = 2.38f;
			config.killRadius = 0.71f;
			config.branchLength = 0.74f;
			config.minRadius = 0.054f;
			config.gamma = 4.0f;
			break;
		case TreeSpecies::Willow:
			config.trunkHeight = 3.0f;
			config.crown.radius = { 9.0f, 7.0f, 8.0f };
			config.crown.shape = CrownShape::Vase;
			config.crown.surfaceBias = 0.65f;
			config.crown.topBias = 0.2f;
			config.crown.upwardBias = 0.26f;
			config.crown.outwardBias = 0.65f;
			config.crown.downwardBias = 0.55f;
			config.influenceRadius = 2.72f;
			config.killRadius = 0.82f;
			config.branchLength = 0.74f;
			config.minRadius = 0.054f;
			config.gamma = 3.0f;
			break;
	}

	if (config.crown.shape == CrownShape::Dome) {
		config.crown.center.y += config.trunkHeight;
	} else {
		config.crown.center.y += config.trunkHeight + config.crown.radius.y;
	}
	return config;
}

LeafInfoForCPU MakeLeafInfo(TreeSpecies species) {
	switch (species) {
		case TreeSpecies::Zelkova:
			return LeafInfoForCPU{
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
			};
		case TreeSpecies::Kunugi:
			return LeafInfoForCPU{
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
			};
		case TreeSpecies::Konara:
			return LeafInfoForCPU{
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
			};
		case TreeSpecies::Beech:
			return LeafInfoForCPU{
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
			};
		case TreeSpecies::Cedar:
			return LeafInfoForCPU{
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
			};
		case TreeSpecies::Pine:
			return LeafInfoForCPU{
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
			};
		case TreeSpecies::Willow:
			return LeafInfoForCPU{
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
			};
		default:
			break;
	}
	return LeafInfoForCPU{};
}