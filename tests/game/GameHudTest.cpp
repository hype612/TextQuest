// Integration tests for GameHud: the HUD presenters wired to the controllers
// of a real built scene, on a UIManager with FakeRenderer. Results are read
// back from the UIElements. Overlay IDs follow creation order: health bar 0,
// minimap 1, boss health bar 2, viewmodel 3.
#include "FakeRenderer.h"
#include "GameSpecific/Game/Difficulty.h"
#include "GameSpecific/Game/GameHud.h"
#include "GameSpecific/Game/SceneBuilder.h"
#include "ScriptedInput.h"
#include "TestArchetypes.h"
#include <algorithm>
#include <gtest/gtest.h>
#include <numbers>
#include <string>
#include <vector>

namespace {

constexpr float pi = std::numbers::pi_v<float>;
constexpr UIElementHandle healthBar = 0;
constexpr UIElementHandle minimap = 1;
constexpr UIElementHandle bossBar = 2;
constexpr UIElementHandle viewmodel = 3;

class GameHudTest : public ::testing::Test {
protected:
  GameHudTest()
      : ui(renderer), builder(input, textureRoot),
        built((registerTestArchetypes(builder), builder.build(42, NORMAL, 1))),
        hud(ui, vec2i{80, 24}, built, 100) {}

  const std::vector<std::string> &content(UIElementHandle h) {
    return ui.elementAt(h)->peekContent();
  }
  Entity &player() { return built.scene->entityAtId(0); }
  Entity &enemy() { return built.scene->entityAtId(1); }

  FakeRenderer renderer;
  ScriptedInput input;
  UIManager ui;
  SceneBuilder builder;
  SceneBuilder::BuiltScene built;
  GameHud hud;
};

} // namespace

TEST_F(GameHudTest, ConstructionCreatesTheFourOverlaysAtTheirPlaces) {
  ASSERT_EQ(renderer.creates.size(), 4u);
  // Health bar bottom-left, minimap top-right, boss bar top-centre of an
  // 80x24 screen.
  EXPECT_EQ(renderer.creates[healthBar].area.x, 1);
  EXPECT_EQ(renderer.creates[healthBar].area.y, 21);
  EXPECT_EQ(renderer.creates[minimap].area.x, 54);
  EXPECT_EQ(renderer.creates[minimap].area.y, 1);
  EXPECT_EQ(renderer.creates[bossBar].area.x, 34);
  EXPECT_EQ(renderer.creates[bossBar].area.y, 1);
}

TEST_F(GameHudTest, BossBarIsHiddenUntilTheBossNoticesThePlayer) {
  ASSERT_FALSE(renderer.visibility.empty());
  EXPECT_EQ(renderer.visibility.back().id, bossBar);
  EXPECT_FALSE(renderer.visibility.back().visible);
}

TEST_F(GameHudTest, HealthBarStartsFull) {
  ASSERT_EQ(content(healthBar).size(), 1u);
  EXPECT_NE(content(healthBar)[0].find(" 100/100"), std::string::npos);
}

TEST_F(GameHudTest, ThePlayerBeingHitShrinksTheHealthBarAndFlashesTheHud) {
  // Arrange
  enemy().setDmg(50);
  // Act
  built.playerCtrl->onHit(player(), enemy());
  // Assert
  EXPECT_EQ(player().health(), 50);
  EXPECT_NE(content(healthBar)[0].find(" 50/100"), std::string::npos);
  EXPECT_TRUE(ui.elementAt(healthBar)->fgColor().has_value());
  EXPECT_TRUE(ui.elementAt(minimap)->fgColor().has_value());
}

TEST_F(GameHudTest, ShootingKicksTheViewmodelAndUpdateSettlesItAgain) {
  // Arrange
  const std::vector<std::string> idle = content(viewmodel);
  input.setKeyDown(EntityAction::SHOOT, true);
  // Act: the player's controller notices the key and tells its observer.
  player().process(0.016f);
  // Assert
  EXPECT_NE(content(viewmodel), idle);
  // Act: the HUD refresh runs the animation to its end
  hud.update(0.2f);
  // Assert
  EXPECT_EQ(content(viewmodel), idle);
}

TEST_F(GameHudTest, UpdateRedrawsTheMinimapForTheCurrentPose) {
  // Arrange
  hud.update(0.016f);
  const std::vector<std::string> facingNorth = content(minimap);
  ASSERT_FALSE(facingNorth.empty());
  // Act: turn the player around on the spot
  Transform turned = player().transform();
  turned.angle += pi;
  player().setTransform(turned);
  hud.update(0.016f);
  // Assert: the arrow points the other way
  EXPECT_NE(content(minimap), facingNorth);
}

TEST(GameHud, BuildsWithoutABossAndCreatesNoBossBar) {
  // Arrange
  FakeRenderer renderer;
  ScriptedInput input;
  UIManager ui(renderer);
  SceneBuilder builder(input, textureRoot);
  registerTestArchetypes(builder);
  SceneBuilder::BuiltScene built = builder.build(42, NORMAL, 0);
  ASSERT_EQ(built.enemyCtrl, nullptr);
  // Act / Assert
  GameHud hud(ui, vec2i{80, 24}, built, 100);
  EXPECT_NO_THROW(hud.update(0.016f));
  EXPECT_EQ(renderer.creates.size(), 3u);
}
