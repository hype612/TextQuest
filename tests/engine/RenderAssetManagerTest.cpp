// MI-használat: ez a fájl Claude Code segítségével készült.
// A hallgató felülvizsgálta és átdolgozta; sorszintű elkülönítés nem lehetséges. Lásd: szakdolgozat 3.13.
// Unit tests for RenderAssetManager's distance shading. getShadingIndex is
// private, so it is observed through the sampled shading variant ('0'..'7').
#include "RenderAssetManager.h"
#include "SceneManager.h"
#include "TestHelpers.h"
#include <gtest/gtest.h>
#include <string>
#include <utility>
#include <vector>

namespace {

// Wall '#' at (0,0) and one entity (ID 0), both with the 8 shading variants.
struct ShadedScene {
  SceneManager scene;
  ControllerScript script;
  ShadedScene() {
    loadMap(scene, makeMap({"#.", ".."}));
    std::vector<std::string> variants = shadingVariants();
    scene.uploadTextureVecForWall('#', variants);
    Entity e(std::make_unique<ScriptedController>(script),
             Transform{{1.5f, 1.5f}, 0.f}, shadingVariants(), 100, 100, 20, 0.2f, 0.3f,
             false, 90.f, 10.f);
    scene.AddEntity(e);
  }
};

char wallChar(RenderAssetManager &assets, float distance) {
  TextureRequest req{0, 0, 4, 0, 4, 0.5f, distance};
  std::string col = assets.charColumn(req);
  return col.empty() ? '?' : col[0];
}

char entityChar(const RenderAssetManager &assets, float distance) {
  return assets.scaledEntityTex(0, 2, 2, distance)[0];
}

// With thresholds {2,4,6}: the variant index is the number of thresholds
// that are <= the distance.
const std::vector<std::pair<float, char>> shadingTable = {
    {0.f, '0'},   {1.99f, '0'}, {2.f, '1'}, {3.99f, '1'},
    {4.f, '2'},   {5.99f, '2'}, {6.f, '3'}, {100.f, '3'}};

} // namespace

TEST(RenderAssetManager, WallColumnIsAlwaysVariantZeroWithShadingOff) {
  ShadedScene s;
  RenderAssetManager assets(s.scene);
  assets.setDistanceShadingThresholds({2.f, 4.f, 6.f});
  assets.setDistanceShading(false);

  for (float d : {0.f, 3.f, 5.f, 100.f}) {
    SCOPED_TRACE(d);
    EXPECT_EQ(wallChar(assets, d), '0');
  }
}

TEST(RenderAssetManager, WallColumnVariantFollowsTheThresholds) {
  ShadedScene s;
  RenderAssetManager assets(s.scene);
  assets.setDistanceShadingThresholds({2.f, 4.f, 6.f});
  assets.setDistanceShading(true);

  for (auto [distance, expected] : shadingTable) {
    SCOPED_TRACE(distance);
    EXPECT_EQ(wallChar(assets, distance), expected);
  }
}

TEST(RenderAssetManager, ShadingEnabledWithoutThresholdsFallsBackToVariantZero) {
  ShadedScene s;
  RenderAssetManager assets(s.scene);
  assets.setDistanceShading(true);

  EXPECT_EQ(wallChar(assets, 50.f), '0');
}

TEST(RenderAssetManager, NoHitRequestGivesAnEmptyColumn) {
  ShadedScene s;
  RenderAssetManager assets(s.scene);

  EXPECT_EQ(assets.charColumn({-1, -1, 4, 0, 4, 0.5f, 3.f}), "");
}

TEST(RenderAssetManager, EntityTextureVariantFollowsTheThresholds) {
  ShadedScene s;
  RenderAssetManager assets(s.scene);
  assets.setDistanceShadingThresholds({2.f, 4.f, 6.f});
  assets.setDistanceShading(true);

  for (auto [distance, expected] : shadingTable) {
    SCOPED_TRACE(distance);
    EXPECT_EQ(entityChar(assets, distance), expected);
  }
}

TEST(RenderAssetManager, EntityTextureIsVariantZeroWithShadingOff) {
  ShadedScene s;
  RenderAssetManager assets(s.scene);
  assets.setDistanceShadingThresholds({2.f, 4.f, 6.f});
  assets.setDistanceShading(false);

  EXPECT_EQ(entityChar(assets, 5.f), '0');
}
