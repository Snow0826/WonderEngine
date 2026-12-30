#include "TreeSpeciesDatabase.h"
#include "JsonLoader.h"
#include <magic_enum/magic_enum.hpp>

void GetTreeConfig(TreeConfig &config) {
	config = GetTreeConfig(config.species);
}

TreeConfig GetTreeConfig(TreeSpecies species) {
	static const auto json = JsonLoader::LoadJsonFile("resources/config/TreeConfig.json");
	const auto name = magic_enum::enum_name(species);
	const auto &data = json.at(std::string(name));
	const auto &crown = data.at("crown");
	const auto &crownCenter = crown.at("center").get<std::array<float, 3>>();
	const auto &crownRadius = crown.at("radius").get<std::array<float, 3>>();
	const auto crownShape = magic_enum::enum_cast<CrownShape>(crown.at("shape").get<std::string>());
	if (!crownShape) {
		throw std::runtime_error("Invalid CrownShape for Species " + std::string(name));
	}

	return {
			.species = species,
			.crown = {
				.center = { crownCenter[0], crownCenter[1], crownCenter[2] },
				.radius = { crownRadius[0], crownRadius[1], crownRadius[2] },
				.shape = magic_enum::enum_cast<CrownShape>(crown.at("shape").get<std::string>()).value_or(CrownShape::Ellipsoid),
				.surfaceBias = crown.at("surfaceBias").get<float>(),
				.topBias = crown.at("topBias").get<float>(),
				.upwardBias = crown.at("upwardBias").get<float>(),
				.outwardBias = crown.at("outwardBias").get<float>(),
				.downwardBias = crown.at("downwardBias").get<float>()
			},
			.leafCount = data.at("leafCount").get<uint32_t>(),
			.tipLeafCount = data.at("tipLeafCount").get<uint32_t>(),
			.branchLeafCount = data.at("branchLeafCount").get<uint32_t>(),
			.minRadius = data.at("minRadius").get<float>(),
			.gamma = data.at("gamma").get<float>(),
			.influenceRadius = data.at("influenceRadius").get<float>(),
			.killRadius = data.at("killRadius").get<float>(),
			.branchLength = data.at("branchLength").get<float>(),
			.trunkHeight = data.at("trunkHeight").get<float>(),
			.randomSeed = data.at("randomSeed").get<uint32_t>(),
			.maxIterations = data.at("maxIterations").get<uint32_t>(),
			.maxBranches = data.at("maxBranches").get<uint32_t>()
	};
}

LeafInfoForCPU GetLeafInfo(TreeSpecies species) {
	static const auto json = JsonLoader::LoadJsonFile("resources/config/LeafInfo.json");
	const auto name = magic_enum::enum_name(species);
	const auto &data = json.at(std::string(name));
	const auto &tipA = data.at("tipA").get<std::array<float, 2>>();
	const auto &tipB = data.at("tipB").get<std::array<float, 2>>();
	const auto &upperControlA = data.at("upperControlA").get<std::array<float, 2>>();
	const auto &upperControlB = data.at("upperControlB").get<std::array<float, 2>>();
	const auto &lowerControlA = data.at("lowerControlA").get<std::array<float, 2>>();
	const auto &lowerControlB = data.at("lowerControlB").get<std::array<float, 2>>();
	const auto &veinA = data.at("veinA").get<std::array<float, 2>>();
	const auto &veinB = data.at("veinB").get<std::array<float, 2>>();
	const auto &veinControlA = data.at("veinControlA").get<std::array<float, 2>>();
	const auto &veinControlB = data.at("veinControlB").get<std::array<float, 2>>();
	const auto &leafColorA = data.at("leafColorA").get<std::array<float, 3>>();
	const auto &leafColorB = data.at("leafColorB").get<std::array<float, 3>>();
	const auto &veinColor = data.at("veinColor").get<std::array<float, 3>>();
	return {
			.uvScaleX = data.at("uvScaleX").get<float>(),
			.tipA = { tipA[0], tipA[1] },
			.tipB = { tipB[0], tipB[1] },
			.upperControlA = { upperControlA[0], upperControlA[1] },
			.upperControlB = { upperControlB[0], upperControlB[1] },
			.lowerControlA = { lowerControlA[0], lowerControlA[1] },
			.lowerControlB = { lowerControlB[0], lowerControlB[1] },
			.veinA = { veinA[0], veinA[1] },
			.veinB = { veinB[0], veinB[1] },
			.veinControlA = { veinControlA[0], veinControlA[1] },
			.veinControlB = { veinControlB[0], veinControlB[1] },
			.minVeinWidth = data.at("minVeinWidth").get<float>(),
			.maxVeinWidth = data.at("maxVeinWidth").get<float>(),
			.leafColorA = { leafColorA[0], leafColorA[1], leafColorA[2] },
			.leafColorB = { leafColorB[0], leafColorB[1], leafColorB[2] },
			.veinColor = { veinColor[0], veinColor[1], veinColor[2] }
	};
}