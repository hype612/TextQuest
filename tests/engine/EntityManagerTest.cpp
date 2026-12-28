// MI-használat: ez a fájl Claude Code segítségével készült.
// A hallgató felülvizsgálta és átdolgozta; sorszintű elkülönítés nem lehetséges. Lásd: szakdolgozat 3.13.
// Unit tests for EntityManager, driven through a real SceneManager (which
// stands in as the map backend) and ScriptedController entities.
#include "SceneManager.h"
#include "TestHelpers.h"
#include <cmath>
#include <gtest/gtest.h>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

constexpr float dt = 0.25f; // above Entity's 0.2 s collision-hook cooldown
constexpr float halfPi = 1.5707964f;

// Adds the entity to the scene and returns its ID.
int add(SceneManager &scene, Entity e) {
  scene.AddEntity(e);
  return static_cast<int>(scene.entities().size()) - 1;
}

} // namespace

// =============
//  IDs
// =============

TEST(EntityManager, AddedEntitiesGetConsecutiveIdsFromZero) {
  ControllerScript s;
  SceneManager scene;
  loadMap(scene, room(7, 7));

  int a = add(scene, makeEntity({2.5f, 2.5f}, 0.f, s));
  int b = add(scene, makeEntity({3.5f, 3.5f}, 0.f, s));
  int c = add(scene, makeEntity({4.5f, 4.5f}, 0.f, s));

  EXPECT_EQ(scene.entityAtId(a).ID(), 0);
  EXPECT_EQ(scene.entityAtId(b).ID(), 1);
  EXPECT_EQ(scene.entityAtId(c).ID(), 2);
}

TEST(EntityManager, AddingAnEntityThatAlreadyHasAnIdThrows) {
  ControllerScript s;
  SceneManager scene;
  Entity e = makeEntity({2.5f, 2.5f}, 0.f, s);
  e.setID(5);

  EXPECT_THROW(scene.AddEntity(e), std::invalid_argument);
}

TEST(EntityManager, RemovedEntityMovesToMinusOneAndStaysInTheContainer) {
  ControllerScript s;
  SceneManager scene;
  loadMap(scene, room(7, 7));
  int id = add(scene, makeEntity({2.5f, 2.5f}, 0.f, s));

  scene.removeEntity(id);

  EXPECT_EQ(scene.entities().size(), 1u);
  EXPECT_EQ(scene.entityAtId(id).transform().position, (vec2f{-1.f, -1.f}));
}

// =============
//  Movement
// =============

TEST(EntityManager, FreeMoveIsApplied) {
  ControllerScript s;
  SceneManager scene;
  loadMap(scene, room(7, 7));
  int id = add(scene, makeEntity({2.5f, 2.5f}, 0.f, s));
  s.intents.push_back({3.5f, 2.5f});

  scene.process(dt);

  EXPECT_EQ(scene.entityAtId(id).transform().position, (vec2f{3.5f, 2.5f}));
  EXPECT_TRUE(s.collisions.empty());
}

TEST(EntityManager, DiagonalMoveIntoWallSlidesAlongIt) {
  ControllerScript s;
  SceneManager scene;
  loadMap(scene, room(7, 5));
  int id = add(scene, makeEntity({3.5f, 1.5f}, 0.f, s));
  // x is free, y would enter the top wall (row 0)
  s.intents.push_back({4.5f, 0.5f});

  scene.process(dt);

  EXPECT_EQ(scene.entityAtId(id).transform().position, (vec2f{4.5f, 1.5f}));
  EXPECT_EQ(s.collisions, (std::vector<Collidable>{Collidable::WALL}));
}

TEST(EntityManager, EntitiesCloserThanTheirRadiiAreBlockedAndBothNotified) {
  ControllerScript sa, sb;
  SceneManager scene;
  loadMap(scene, room(7, 7));
  int a = add(scene, makeEntity({2.5f, 2.5f}, 0.f, sa)); // radius 0.2
  int b = add(scene, makeEntity({3.3f, 2.5f}, 0.f, sb));
  sa.intents.push_back({3.0f, 2.5f}); // would end 0.3 from b, radii sum 0.4

  scene.process(dt);

  EXPECT_EQ(scene.entityAtId(a).transform().position, (vec2f{2.5f, 2.5f}));
  EXPECT_EQ(scene.entityAtId(b).transform().position, (vec2f{3.3f, 2.5f}));
  EXPECT_EQ(sa.collisions, (std::vector<Collidable>{Collidable::ENTITY}));
  EXPECT_EQ(sb.collisions, (std::vector<Collidable>{Collidable::ENTITY}));
}

// =============
//  States
// =============

TEST(EntityManager, DeadEnemyIsMovedToMinusOne) {
  ControllerScript s;
  SceneManager scene;
  loadMap(scene, room(7, 7));
  EntityOpts dead;
  dead.hp = 0;
  int id = add(scene, makeEntity({2.5f, 2.5f}, 0.f, s, dead));

  scene.process(dt);

  EXPECT_EQ(scene.entityAtId(id).transform().position, (vec2f{-1.f, -1.f}));
  EXPECT_FALSE(scene.sceneOver());
}

TEST(EntityManager, DeadPlayerEndsTheScene) {
  ControllerScript s;
  SceneManager scene;
  loadMap(scene, room(7, 7));
  EntityOpts dead;
  dead.hp = 0;
  dead.isPlayer = true;
  add(scene, makeEntity({2.5f, 2.5f}, 0.f, s, dead));

  scene.process(dt);

  EXPECT_TRUE(scene.sceneOver());
  EXPECT_FALSE(scene.playerWon());
}

// =============
//  Projectiles
// =============

// Shooter faces +x (angle pi/2) in a 1-high corridor.
namespace {
struct Corridor {
  SceneManager scene;
  ControllerScript shooterScript;
  int shooter;
  explicit Corridor(const MapData &map) {
    loadMap(scene, map);
    shooter = add(scene, makeEntity({1.5f, 1.5f}, halfPi, shooterScript));
    scene.entityAtId(shooter).setShooting(true);
  }
};

MapData corridor(int length) {
  return makeMap({std::string(length, '#'),
                  "#" + std::string(length - 2, '.') + "#",
                  std::string(length, '#')});
}
} // namespace

TEST(EntityManager, ShotHitsOnlyTheClosestEntityOnTheRay) {
  ControllerScript near, far;
  Corridor c(corridor(20));
  add(c.scene, makeEntity({5.5f, 1.5f}, 0.f, near));
  add(c.scene, makeEntity({9.5f, 1.5f}, 0.f, far));

  c.scene.process(dt);

  EXPECT_EQ(near.hitByIds, (std::vector<int>{c.shooter}));
  EXPECT_TRUE(far.hitByIds.empty());
}

TEST(EntityManager, ShotDoesNotPassThroughAWall) {
  ControllerScript target;
  MapData m = corridor(12);
  m.map[1 * m.w + 4] = '#'; // wall between shooter and target
  Corridor c(m);
  add(c.scene, makeEntity({8.5f, 1.5f}, 0.f, target));

  c.scene.process(dt);

  EXPECT_TRUE(target.hitByIds.empty());
}

TEST(EntityManager, ShotHasNoMaximumRangeAndHitsAFarTarget) {
  ControllerScript near, far;
  Corridor c(corridor(60));
  add(c.scene, makeEntity({15.5f, 1.5f}, 0.f, near));
  Corridor d(corridor(60));
  add(d.scene, makeEntity({50.5f, 1.5f}, 0.f, far));

  c.scene.process(dt);
  d.scene.process(dt);

  EXPECT_EQ(near.hitByIds, (std::vector<int>{c.shooter}));
  EXPECT_EQ(far.hitByIds, (std::vector<int>{d.shooter}));
}

TEST(EntityManager, WallStillBlocksAShotAtAFarTarget) {
  ControllerScript far;
  MapData m = corridor(60);
  m.map[1 * m.w + 25] = '#'; // wall between shooter and the far target
  Corridor c(m);
  add(c.scene, makeEntity({50.5f, 1.5f}, 0.f, far));

  c.scene.process(dt);

  EXPECT_TRUE(far.hitByIds.empty());
}

TEST(EntityManager, ShooterNeverHitsItself) {
  Corridor c(corridor(10));

  c.scene.process(dt);

  EXPECT_TRUE(c.shooterScript.hitByIds.empty());
}

// =============
//  Visibility
// =============

namespace {
// Observer at (5.5, 5.5) facing +y, FOV 90 deg, view distance 10, in a big room.
struct Lookout {
  SceneManager scene;
  ControllerScript observer, target;
  explicit Lookout(vec2f targetPos, float viewDistance = 10.f,
                   const MapData &map = room(13, 13)) {
    loadMap(scene, map);
    EntityOpts o;
    o.viewDistance = viewDistance;
    add(scene, makeEntity({5.5f, 5.5f}, 0.f, observer, o));
    add(scene, makeEntity(targetPos, 0.f, target));
  }
};
} // namespace

TEST(EntityManager, TargetInFovAndRangeWithClearLineIsVisible) {
  Lookout l({5.5f, 8.5f});

  l.scene.process(dt);

  EXPECT_EQ(l.observer.visibleIds, (std::vector<int>{1}));
}

TEST(EntityManager, TargetOutsideTheFovIsNotVisible) {
  Lookout behind({5.5f, 3.5f});
  Lookout side({8.5f, 5.5f});

  behind.scene.process(dt);
  side.scene.process(dt);

  EXPECT_TRUE(behind.observer.visibleIds.empty());
  EXPECT_TRUE(side.observer.visibleIds.empty());
}

TEST(EntityManager, TargetBeyondTheViewDistanceIsNotVisible) {
  Lookout l({5.5f, 10.5f}, 3.f);

  l.scene.process(dt);

  EXPECT_TRUE(l.observer.visibleIds.empty());
}

TEST(EntityManager, TargetBehindAWallIsNotVisible) {
  MapData m = room(13, 13);
  m.map[7 * m.w + 5] = '#'; // between (5.5,5.5) and (5.5,9.5)
  Lookout l({5.5f, 9.5f}, 10.f, m);

  l.scene.process(dt);

  EXPECT_TRUE(l.observer.visibleIds.empty());
}

TEST(EntityManager, TargetDirectlyInFrontOfAWallIsVisible) {
  // (5.5,11.5) is the last floor cell before the border wall
  Lookout l({5.5f, 11.5f}, 10.f);

  l.scene.process(dt);

  EXPECT_FALSE(l.observer.visibleIds.empty());
}

// =============
//  Sorting
// =============

TEST(EntityManager, EntitiesSortedByDistanceAreAscending) {
  ControllerScript s;
  SceneManager scene;
  loadMap(scene, room(12, 5));
  add(scene, makeEntity({6.5f, 2.5f}, 0.f, s)); // id 0, distance 5
  add(scene, makeEntity({2.5f, 2.5f}, 0.f, s)); // id 1, distance 1
  add(scene, makeEntity({4.5f, 2.5f}, 0.f, s)); // id 2, distance 3

  auto sorted = scene.entitiesSortedByDistanceTo({1.5f, 2.5f});

  ASSERT_EQ(sorted.size(), 3u);
  EXPECT_EQ(sorted[0].id, 1);
  EXPECT_EQ(sorted[1].id, 2);
  EXPECT_EQ(sorted[2].id, 0);
}
