// MI-használat: ez a fájl Claude Code segítségével készült.
// A hallgató felülvizsgálta és átdolgozta; sorszintű elkülönítés nem lehetséges. Lásd: szakdolgozat 3.13.
// Unit tests for EnemyBehaviorController, driven through Entity::process /
// Entity::onVisible / Entity::onHit. The jitter and miss rolls use rand(), so
// every test starts from a fixed seed.
#include "GameSpecific/Headers/EnemyBehaviorController.h"
#include "GameSpecific/Headers/PlayerBehaviorController.h"
#include "RecordingObservers.h"
#include "ScriptedInput.h"
#include "TerrainCollidable.h"
#include "TestHelpers.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <gtest/gtest.h>
#include <string>
#include <vector>

namespace {

constexpr float dt = 0.05f;

class EnemyControllerTest : public ::testing::Test {
protected:
  void SetUp() override { srand(1); }

  // Enemy at `pos` facing +y. Speed 2 u/s, turn speed 2 rad/s.
  Entity makeEnemy(vec2f pos, std::vector<vec2f> patrol, float shootCooldown = 1.f,
                   float shootDistance = 5.f, float reactionDelay = 0.f,
                   float missChance = 0.f) {
    auto c = std::make_unique<EnemyBehaviorController>(
        std::move(patrol), shootCooldown, shootDistance, reactionDelay,
        missChance);
    controller = c.get();
    controller->setStateObserver(&states);
    Entity e = makeEntity(pos, 0.f, std::move(c));
    e.setMoveSpeedAllDirectons(2.f);
    e.setTurnSpeedAlldirections(2.f);
    return e;
  }

  Entity makePlayer(vec2f pos) {
    EntityOpts o;
    o.isPlayer = true;
    return makeEntity(pos, 0.f, playerScript, o);
  }

  // One tick, applying the intent the way EntityManager would.
  static void step(Entity &e, float dt) {
    vec2f p = e.process(dt);
    e.setTransform({p, e.transform().angle});
  }

  EnemyBehaviorController *controller = nullptr;
  RecordingEnemyStateObserver states;
  ControllerScript playerScript;
};

} // namespace

// =============
//  Patrol
// =============

TEST_F(EnemyControllerTest, StartsIdleAndWalksTowardPatrolPointZero) {
  Entity enemy = makeEnemy({2.f, 2.f}, {{2.f, 4.f}, {2.f, 6.f}});

  vec2f intent = enemy.process(dt);

  EXPECT_GT(intent.y, 2.f);
  EXPECT_NEAR(intent.x, 2.f, 1e-5f);
  EXPECT_TRUE(states.states.empty()); // still IDLE, no state change
}

TEST_F(EnemyControllerTest, PatrolGoesThroughThePointsInPingPongOrder) {
  const std::vector<vec2f> points = {{2.f, 4.f}, {2.f, 6.f}, {2.f, 8.f}};
  Entity enemy = makeEnemy({2.f, 2.f}, points);

  std::vector<int> visited; // each time the enemy reaches a different point
  for (int i = 0; i < 1200; ++i) {
    step(enemy, dt);
    for (int p = 0; p < 3; ++p) {
      vec2f d = enemy.transform().position - points[p];
      if (d.x * d.x + d.y * d.y <= 0.04f &&
          (visited.empty() || visited.back() != p))
        visited.push_back(p);
    }
  }

  ASSERT_GE(visited.size(), 5u);
  EXPECT_EQ(std::vector<int>(visited.begin(), visited.begin() + 5),
            (std::vector<int>{0, 1, 2, 1, 0}));
}

TEST_F(EnemyControllerTest, FewerThanTwoPatrolPointsStaysPut) {
  Entity none = makeEnemy({2.f, 2.f}, {});
  Entity one = makeEnemy({2.f, 2.f}, {{2.f, 6.f}});

  for (int i = 0; i < 20; ++i) {
    step(none, dt);
    step(one, dt);
  }

  EXPECT_EQ(none.transform().position, (vec2f{2.f, 2.f}));
  EXPECT_EQ(one.transform().position, (vec2f{2.f, 2.f}));
}

// =============
//  State changes
// =============

TEST_F(EnemyControllerTest, SeeingThePlayerWithinShootingDistanceStartsAnAttack) {
  Entity enemy = makeEnemy({2.f, 2.f}, {});
  Entity player = makePlayer({2.f, 4.f});
  enemy.onVisible(player);

  enemy.process(dt);

  EXPECT_EQ(states.states, (std::vector<std::string>{"ATTACK"}));
}

TEST_F(EnemyControllerTest, ChaseAndAttackFollowTheDistanceAndNotifyOncePerChange) {
  Entity enemy = makeEnemy({2.f, 2.f}, {});
  Entity player = makePlayer({2.f, 12.f});
  enemy.onVisible(player);

  enemy.process(dt);
  enemy.process(dt); // no change: no second notification
  player.setTransform({{2.f, 4.f}, 0.f});
  enemy.process(dt);
  enemy.process(dt);
  player.setTransform({{2.f, 12.f}, 0.f});
  enemy.process(dt);

  EXPECT_EQ(states.states,
            (std::vector<std::string>{"CHASE", "ATTACK", "CHASE"}));
}

TEST_F(EnemyControllerTest, OnlyThePlayerIsRegisteredAsATarget) {
  Entity enemy = makeEnemy({2.f, 2.f}, {});
  ControllerScript otherScript;
  Entity other = makeEntity({2.f, 4.f}, 0.f, otherScript); // not a player
  enemy.onVisible(other);

  enemy.process(dt);

  EXPECT_TRUE(states.states.empty());
}

// =============
//  Shooting
// =============

TEST_F(EnemyControllerTest, MissChanceOneNeverShoots) {
  Entity enemy = makeEnemy({2.f, 2.f}, {}, 1.f, 5.f, 0.f, 1.f);
  Entity player = makePlayer({2.f, 4.f});
  enemy.onVisible(player);

  bool everShot = false;
  for (int i = 0; i < 200; ++i) {
    enemy.process(0.5f);
    everShot = everShot || enemy.shooting();
  }

  EXPECT_FALSE(everShot);
}

TEST_F(EnemyControllerTest, MissChanceZeroShootsAgainOnlyAfterTheCooldown) {
  Entity enemy = makeEnemy({2.f, 2.f}, {}, 1.f, 5.f, 0.f, 0.f);
  Entity player = makePlayer({2.f, 4.f});
  enemy.onVisible(player);

  enemy.process(0.5f);
  EXPECT_TRUE(enemy.shooting()); // no reaction delay: first shot right away
  enemy.process(0.5f);
  EXPECT_FALSE(enemy.shooting());
  enemy.process(0.6f); // 1.1 s since the shot
  EXPECT_TRUE(enemy.shooting());
}

TEST_F(EnemyControllerTest, FirstShotWaitsForTheReactionDelay) {
  Entity enemy = makeEnemy({2.f, 2.f}, {}, 1.f, 5.f, 1.f, 0.f);
  Entity player = makePlayer({2.f, 4.f});
  enemy.onVisible(player);

  int firstShotTick = -1;
  for (int i = 1; i <= 40 && firstShotTick < 0; ++i) {
    enemy.process(0.1f);
    if (enemy.shooting())
      firstShotTick = i;
  }

  // The delay is 1 s plus up to 49 % jitter, counted from the first tick
  EXPECT_GE(firstShotTick, 11);
  EXPECT_LE(firstShotTick, 17);
}

// =============
//  Damage and death
// =============

TEST_F(EnemyControllerTest, OnHitReportsTheRemainingHealth) {
  Entity enemy = makeEnemy({2.f, 2.f}, {});
  Entity player = makePlayer({2.f, 4.f});
  RecordingHealthObserver health;
  controller->setHealthObserver(&health);
  player.setDmg(30);

  enemy.onHit(player);

  ASSERT_EQ(health.values.size(), 1u);
  EXPECT_EQ(enemy.health(), 70);
  EXPECT_EQ(health.values[0], 70);
}

TEST_F(EnemyControllerTest, DeadEnemyNeitherShootsNorReportsStates) {
  Entity enemy = makeEnemy({2.f, 2.f}, {}, /*shootCooldown=*/0.f);
  Entity player = makePlayer({2.f, 4.f});
  enemy.onVisible(player);
  enemy.setHealth(0);

  step(enemy, dt);

  EXPECT_FALSE(enemy.shooting());
  EXPECT_TRUE(states.states.empty());
}

// =============
//  Heal on death
// =============

namespace {

// An enemy worth 15 health on death, and a damaged player with a real
// controller to receive it. Enemies have 100 health.
class EnemyHealOnDeathTest : public EnemyControllerTest {
protected:
  Entity makeHealablePlayer() {
    auto c = std::make_unique<PlayerBehaviorController>(input);
    playerCtrl = c.get();
    EntityOpts o;
    o.isPlayer = true;
    Entity e = makeEntity({2.f, 4.f}, 0.f, std::move(c), o);
    e.setHealth(50);
    return e;
  }

  Entity makeTarget() {
    Entity e = makeEnemy({2.f, 2.f}, {});
    controller->setHealOnDeath(playerCtrl, 15);
    return e;
  }

  ScriptedInput input;
  PlayerBehaviorController *playerCtrl = nullptr;
};

} // namespace

TEST_F(EnemyHealOnDeathTest, KillingShotByThePlayerHeals) {
  Entity player = makeHealablePlayer();
  Entity enemy = makeTarget();
  player.setDmg(100); // exactly lethal

  enemy.onHit(player);

  EXPECT_EQ(player.health(), 65);
}

TEST_F(EnemyHealOnDeathTest, NonLethalHitDoesNotHeal) {
  Entity player = makeHealablePlayer();
  Entity enemy = makeTarget();
  player.setDmg(99);

  enemy.onHit(player);

  EXPECT_EQ(player.health(), 50);
}

TEST_F(EnemyHealOnDeathTest, HittingADeadEnemyDoesNotHealAgain) {
  Entity player = makeHealablePlayer();
  Entity enemy = makeTarget();
  player.setDmg(100);
  enemy.onHit(player);

  enemy.onHit(player);

  EXPECT_EQ(player.health(), 65);
}

TEST_F(EnemyHealOnDeathTest, KillByAnotherEnemyDoesNotHeal) {
  Entity player = makeHealablePlayer();
  Entity enemy = makeTarget();
  ControllerScript otherScript;
  Entity other = makeEntity({2.f, 6.f}, 0.f, otherScript); // not a player
  other.setDmg(100);

  enemy.onHit(other);

  EXPECT_LE(enemy.health(), 0);
  EXPECT_EQ(player.health(), 50);
  EXPECT_EQ(other.health(), 100);
}

// =============
//  Collisions between patrolling enemies
// =============

namespace {

// Number of ticks the enemy neither moves nor turns after `onCollision`.
int standStillTicks(Entity &enemy) {
  int ticks = 0;
  for (; ticks < 100; ++ticks) {
    vec2f before = enemy.transform().position;
    float angleBefore = enemy.transform().angle;
    vec2f p = enemy.process(dt);
    enemy.setTransform({p, enemy.transform().angle});
    if (enemy.transform().position != before ||
        enemy.transform().angle != angleBefore)
      break;
  }
  return ticks;
}

} // namespace

TEST_F(EnemyControllerTest, BumpingAnEntityMakesAPatrollingEnemyWaitAndWalkBack) {
  Entity enemy = makeEnemy({2.f, 2.f}, {{2.f, 4.f}, {2.f, 10.f}, {2.f, 16.f}});
  for (int i = 0; i < 400 && enemy.transform().position.y < 7.f; ++i)
    step(enemy, dt); // past point 0, now heading for point 1
  ASSERT_GT(enemy.transform().position.y, 6.9f);
  ControllerScript otherScript;
  Entity other = makeEntity({2.f, 5.f}, 0.f, otherScript);
  const vec2f stuckAt = enemy.transform().position;

  controller->onCollision(enemy, other);

  // Waits at least 0.3 s without moving.
  for (int i = 0; i < 5; ++i) {
    step(enemy, dt);
    EXPECT_EQ(enemy.transform().position, stuckAt);
  }
  // Afterwards it walks back towards point 0 instead of on to point 1.
  float maxY = stuckAt.y;
  float minY = stuckAt.y;
  for (int i = 0; i < 70; ++i) {
    step(enemy, dt);
    maxY = std::max(maxY, enemy.transform().position.y);
    minY = std::min(minY, enemy.transform().position.y);
  }
  EXPECT_LE(maxY, stuckAt.y + 0.05f);
  EXPECT_LT(minY, stuckAt.y - 1.f);
}

TEST_F(EnemyControllerTest, CollisionWaitIsBetweenPointThreeAndOneSecond) {
  ControllerScript otherScript;
  Entity other = makeEntity({2.f, 5.f}, 0.f, otherScript);
  bool differ = false;
  int first = -1;
  for (unsigned seed = 1; seed <= 20; ++seed) {
    srand(seed);
    Entity enemy = makeEnemy({2.f, 2.f}, {{2.f, 4.f}, {2.f, 6.f}});
    controller->onCollision(enemy, other);
    const int ticks = standStillTicks(enemy);
    EXPECT_GE(ticks * dt, 0.3f - dt);
    EXPECT_LE(ticks * dt, 1.0f + dt);
    if (first < 0)
      first = ticks;
    differ = differ || ticks != first;
  }
  EXPECT_TRUE(differ); // the two enemies do not wake up in sync
}

TEST_F(EnemyControllerTest, WallCollisionsAndNonPatrollingEnemiesAreUnaffected) {
  TerrainCollidable wall({2, 3});
  Entity patrol = makeEnemy({2.f, 2.f}, {{2.f, 4.f}, {2.f, 6.f}});
  controller->onCollision(patrol, wall);
  const vec2f start = patrol.transform().position;
  step(patrol, dt);
  EXPECT_GT(patrol.transform().position.y, start.y); // keeps walking

  ControllerScript otherScript;
  Entity other = makeEntity({2.f, 3.f}, 0.f, otherScript);
  Entity chaser = makeEnemy({2.f, 2.f}, {{2.f, 4.f}, {2.f, 6.f}});
  Entity player = makePlayer({2.f, 20.f});
  chaser.onVisible(player);
  step(chaser, dt); // IDLE -> CHASE
  controller->onCollision(chaser, other);
  const vec2f before = chaser.transform().position;
  step(chaser, dt);
  EXPECT_GT(chaser.transform().position.y, before.y); // still chasing
}

TEST(EnemyPatrolCollision, TwoEnemiesMeetingInACorridorGetFree) {
  srand(3);
  SceneManager scene;
  loadMap(scene, room(14, 5)); // corridor: floor x 1..12, y 1..3
  auto make = [&](vec2f pos, std::vector<vec2f> patrol) {
    auto c = std::make_unique<EnemyBehaviorController>(std::move(patrol), 1.f,
                                                       5.f);
    Entity e = makeEntity(pos, 0.f, std::move(c));
    e.setMoveSpeedAllDirectons(2.f);
    e.setTurnSpeedAlldirections(2.f);
    scene.AddEntity(e);
    return static_cast<int>(scene.entities().size()) - 1;
  };
  const vec2f left{2.5f, 2.5f}, right{11.5f, 2.5f};
  const int a = make(left, {right, left});
  const int b = make(right, {left, right});
  auto gap = [&] {
    return scene.entityAtId(b).transform().position.x -
           scene.entityAtId(a).transform().position.x;
  };

  int ticks = 0;
  while (gap() > 0.45f && ticks++ < 600)
    scene.process(dt);
  ASSERT_LT(ticks, 600) << "enemies never met";
  const float meetA = scene.entityAtId(a).transform().position.x;
  const float meetB = scene.entityAtId(b).transform().position.x;

  for (int i = 0; i < 100; ++i) // 5 s
    scene.process(dt);

  EXPECT_LT(scene.entityAtId(a).transform().position.x, meetA - 1.f);
  EXPECT_GT(scene.entityAtId(b).transform().position.x, meetB + 1.f);
}
