// Unit tests for EnemyBehaviorController, driven through Entity::process /
// Entity::onVisible / Entity::onHit. The jitter and miss rolls use rand(), so
// every test starts from a fixed seed.
#include "GameSpecific/Headers/EnemyBehaviorController.h"
#include "RecordingObservers.h"
#include "TestHelpers.h"
#include <cmath>
#include <cstdlib>
#include <gtest/gtest.h>
#include <string>
#include <vector>

namespace {

constexpr float kDt = 0.05f;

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

  vec2f intent = enemy.process(kDt);

  EXPECT_GT(intent.y, 2.f);
  EXPECT_NEAR(intent.x, 2.f, 1e-5f);
  EXPECT_TRUE(states.states.empty()); // still IDLE, no state change
}

TEST_F(EnemyControllerTest, PatrolGoesThroughThePointsInPingPongOrder) {
  const std::vector<vec2f> points = {{2.f, 4.f}, {2.f, 6.f}, {2.f, 8.f}};
  Entity enemy = makeEnemy({2.f, 2.f}, points);

  std::vector<int> visited; // each time the enemy reaches a different point
  for (int i = 0; i < 1200; ++i) {
    step(enemy, kDt);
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
    step(none, kDt);
    step(one, kDt);
  }

  EXPECT_EQ(none.transform().position, (vec2f{2.f, 2.f}));
  EXPECT_EQ(one.transform().position, (vec2f{2.f, 2.f}));
}

// =============
//  State changes
// =============

TEST_F(EnemyControllerTest, SeeingThePlayerBeyondShootingDistanceStartsAChase) {
  Entity enemy = makeEnemy({2.f, 2.f}, {});
  Entity player = makePlayer({2.f, 12.f}); // 10 away, shooting distance 5
  enemy.onVisible(player);

  enemy.process(kDt);

  EXPECT_EQ(states.states, (std::vector<std::string>{"CHASE"}));
}

TEST_F(EnemyControllerTest, SeeingThePlayerWithinShootingDistanceStartsAnAttack) {
  Entity enemy = makeEnemy({2.f, 2.f}, {});
  Entity player = makePlayer({2.f, 4.f});
  enemy.onVisible(player);

  enemy.process(kDt);

  EXPECT_EQ(states.states, (std::vector<std::string>{"ATTACK"}));
}

TEST_F(EnemyControllerTest, ChaseAndAttackFollowTheDistanceAndNotifyOncePerChange) {
  Entity enemy = makeEnemy({2.f, 2.f}, {});
  Entity player = makePlayer({2.f, 12.f});
  enemy.onVisible(player);

  enemy.process(kDt);
  enemy.process(kDt); // no change: no second notification
  player.setTransform({{2.f, 4.f}, 0.f});
  enemy.process(kDt);
  enemy.process(kDt);
  player.setTransform({{2.f, 12.f}, 0.f});
  enemy.process(kDt);

  EXPECT_EQ(states.states,
            (std::vector<std::string>{"CHASE", "ATTACK", "CHASE"}));
}

TEST_F(EnemyControllerTest, OnlyThePlayerIsRegisteredAsATarget) {
  Entity enemy = makeEnemy({2.f, 2.f}, {});
  ControllerScript otherScript;
  Entity other = makeEntity({2.f, 4.f}, 0.f, otherScript); // not a player
  enemy.onVisible(other);

  enemy.process(kDt);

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
//  Damage
// =============

TEST_F(EnemyControllerTest, HitLowersHealthByTheAttackersDamage) {
  Entity enemy = makeEnemy({2.f, 2.f}, {});
  Entity player = makePlayer({2.f, 4.f});
  player.setDmg(30);

  enemy.onHit(player);

  EXPECT_EQ(enemy.health(), 70);
}

// =============
//  Damage and death
// =============

TEST_F(EnemyControllerTest, OnHitReportsTheRemainingHealth) {
  Entity enemy = makeEnemy({2.f, 2.f}, {});
  Entity player = makePlayer({2.f, 4.f});
  RecordingHealthObserver health;
  controller->setHealthObserver(&health);
  const int before = enemy.health();

  enemy.onHit(player);

  ASSERT_EQ(health.values.size(), 1u);
  EXPECT_EQ(health.values[0], enemy.health());
  EXPECT_LT(health.values[0], before);
}

TEST_F(EnemyControllerTest, DeadEnemyNeitherShootsNorReportsStates) {
  Entity enemy = makeEnemy({2.f, 2.f}, {}, /*shootCooldown=*/0.f);
  Entity player = makePlayer({2.f, 4.f});
  enemy.onVisible(player);
  enemy.setHealth(0);

  step(enemy, kDt);

  EXPECT_FALSE(enemy.shooting());
  EXPECT_TRUE(states.states.empty());
}
