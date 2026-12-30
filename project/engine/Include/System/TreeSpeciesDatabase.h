#pragma once
#include <TreeGenerator.h>
#include <LeafInfo.h>

/// @brief 樹種の設定を取得する
/// @param config 取得する木の設定
void GetTreeConfig(TreeConfig &config);

/// @brief 指定された樹種の設定を取得する
/// @param species 樹種
/// @return 生成された木の設定
TreeConfig GetTreeConfig(TreeSpecies species);

/// @brief 指定された樹種の葉の情報を取得する
/// @param species 樹種
/// @return 生成された葉の情報
LeafInfoForCPU GetLeafInfo(TreeSpecies species);