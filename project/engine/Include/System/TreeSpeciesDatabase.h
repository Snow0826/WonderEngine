#pragma once
#include <TreeGenerator.h>
#include <LeafInfo.h>

/// @brief 樹種の設定を生成する 
/// @param config 生成する木の設定
void MakeTreeConfig(TreeConfig &config);

/// @brief 指定された樹種の設定を生成する
/// @param species 樹種
/// @return 生成された木の設定
TreeConfig MakeTreeConfig(TreeSpecies species);

/// @brief 指定された樹種の葉の情報を生成する
/// @param species 樹種
/// @return 生成された葉の情報
LeafInfoForCPU MakeLeafInfo(TreeSpecies species);