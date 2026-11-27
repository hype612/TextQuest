// Unit tests for the map queries of MapManager and SceneManager: bounds, walls,
// wall textures, canMoveTo and the win condition.
#include "MapManager.h"
#include "SceneManager.h"
#include "TestHelpers.h"
#include <gtest/gtest.h>
#include <string>

namespace {

const MapData smallRoom = makeMap({"####",
                                   "#..X",
                                   "####"});

const MapData pillar = makeMap({".....",
                                ".....",
                                "..#..",
                                ".....",
                                "....."});

} 

// =============
//  MapManager
// =============

TEST(MapManager, CellsAtTheBordersAreInBounds) {
  MapManager m(smallRoom.map, smallRoom.w, smallRoom.h);

  EXPECT_FALSE(m.isOutOfBounds(0, 0));
  EXPECT_FALSE(m.isOutOfBounds(3, 0));
  EXPECT_FALSE(m.isOutOfBounds(0, 2));
  EXPECT_FALSE(m.isOutOfBounds(3, 2));
}

TEST(MapManager, CellsJustOutsideTheBordersAreOutOfBounds) {
  MapManager m(smallRoom.map, smallRoom.w, smallRoom.h);

  EXPECT_TRUE(m.isOutOfBounds(-1, 0));
  EXPECT_TRUE(m.isOutOfBounds(0, -1));
  EXPECT_TRUE(m.isOutOfBounds(4, 0));
  EXPECT_TRUE(m.isOutOfBounds(0, 3));
}

TEST(MapManager, FloorIsNotAWallAndEveryOtherCharacterIs) {
  MapManager m(smallRoom.map, smallRoom.w, smallRoom.h);

  EXPECT_FALSE(m.isWall(1, 1)); // '.'
  EXPECT_TRUE(m.isWall(0, 0));  // '#'
  EXPECT_TRUE(m.isWall(3, 1));  // 'X'
}

TEST(MapManager, OutOfBoundsCellIsNotAWall) {
  MapManager m(smallRoom.map, smallRoom.w, smallRoom.h);

  EXPECT_FALSE(m.isWall(-1, 0));
  EXPECT_FALSE(m.isWall(4, 1));
}

TEST(MapManager, WallTextureIsLookedUpByMapCharacter) {
  MapManager m(smallRoom.map, smallRoom.w, smallRoom.h);
  m.uploadWallTextureFor('#', "a\n");
  m.uploadWallTextureFor('X', "b\n");

  EXPECT_EQ(m.wallTexFor('#')->get(), "a\n");
  EXPECT_EQ(m.wallTexFor('X')->get(), "b\n");
  EXPECT_FALSE(m.wallTexFor('?').has_value());
}

TEST(MapManager, WallTextureAtUsesTheCharacterOfThatCell) {
  MapManager m(smallRoom.map, smallRoom.w, smallRoom.h);
  m.uploadWallTextureFor('#', "a\n");
  m.uploadWallTextureFor('X', "b\n");

  EXPECT_EQ(m.wallTextureAt(0, 0)->get(), "a\n");
  EXPECT_EQ(m.wallTextureAt(3, 1)->get(), "b\n");
  EXPECT_FALSE(m.wallTextureAt(1, 1).has_value()); // floor has no texture
  EXPECT_FALSE(m.wallTextureAt(9, 9).has_value()); // out of bounds
}

TEST(MapManager, WallTexColumnOutOfBoundsIsEmpty) {
  MapManager m(smallRoom.map, smallRoom.w, smallRoom.h);
  m.uploadWallTextureFor('#', "a\n");

  EXPECT_EQ(m.wallTexColumnAt(-1, 0, 4, 0.5f, 0, 4), "");
}

// ================
//  SceneManager
// ================

TEST(SceneManagerMap, EntityInTheOpenCanMove) {
  SceneManager scene;
  loadMap(scene, pillar);

  EXPECT_TRUE(scene.canMoveTo({1.5f, 1.5f}, 0.2f));
}

TEST(SceneManagerMap, CornerOfTheRadiusTouchingAWallBlocksTheMove) {
  SceneManager scene;
  loadMap(scene, pillar);

  // The center (1.9, 1.9) is on floor
  // only the (+r, +r) corner enters the
  // wall cell (2,2).
  EXPECT_FALSE(scene.canMoveTo({1.9f, 1.9f}, 0.2f));
}

TEST(SceneManagerMap, RadiusZeroOnlyChecksTheCenterCell) {
  SceneManager scene;
  loadMap(scene, pillar);

  EXPECT_TRUE(scene.canMoveTo({1.9f, 1.9f}, 0.f));
  EXPECT_FALSE(scene.canMoveTo({2.5f, 2.5f}, 0.f));
}

TEST(SceneManagerMap, MovingOutOfTheMapIsBlocked) {
  SceneManager scene;
  loadMap(scene, pillar);

  EXPECT_FALSE(scene.canMoveTo({-0.5f, 1.5f}, 0.f));
  EXPECT_FALSE(scene.canMoveTo({1.5f, 5.5f}, 0.f));
  // Inside the last cell, but the radius reaches over the edge
  EXPECT_TRUE(scene.canMoveTo({4.9f, 4.9f}, 0.f));
  EXPECT_FALSE(scene.canMoveTo({4.9f, 4.9f}, 0.2f));
}

TEST(SceneManagerMap, SceneIsNotOverAtTheStart) {
  SceneManager scene;

  EXPECT_FALSE(scene.sceneOver());
  EXPECT_FALSE(scene.playerWon());
}

TEST(SceneManagerMap, WinConditionEndsTheSceneOnceItHolds) {
  SceneManager scene;
  loadMap(scene, pillar);
  bool won = false;
  scene.setWinCondition([&won](const SceneManager &) { return won; });

  scene.process(0.016f);
  EXPECT_FALSE(scene.sceneOver());
  EXPECT_FALSE(scene.playerWon());

  won = true;
  scene.process(0.016f);
  EXPECT_TRUE(scene.sceneOver());
  EXPECT_TRUE(scene.playerWon());
}

TEST(SceneManagerMap, PlayerDeathEndsTheSceneWithoutAWin) {
  SceneManager scene;

  scene.playerDiedNotify();

  EXPECT_TRUE(scene.sceneOver());
  EXPECT_FALSE(scene.playerWon());
}
