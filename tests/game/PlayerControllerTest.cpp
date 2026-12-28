// MI-használat: ez a fájl Claude Code segítségével készült.
// A hallgató felülvizsgálta és átdolgozta; sorszintű elkülönítés nem lehetséges. Lásd: szakdolgozat 3.13.
// Unit tests for PlayerBehaviorController, driven through Entity::process /
// Entity::onHit with a ScriptedInput.
#include "GameSpecific/Headers/PlayerBehaviorController.h"
#include "RecordingObservers.h"
#include "ScriptedInput.h"
#include "TestHelpers.h"
#include <cmath>
#include <gtest/gtest.h>
#include <numbers>

namespace {

constexpr float speed = 2.f;
constexpr float turnSpeed = 1.f;
constexpr float dt = 0.1f;
constexpr float step = speed * dt;

class PlayerControllerTest : public ::testing::Test {
protected:
  PlayerControllerTest() : player(makePlayer()) {}

  Entity makePlayer() {
    auto c = std::make_unique<PlayerBehaviorController>(input);
    controller = c.get();
    EntityOpts o;
    o.isPlayer = true;
    Entity e = makeEntity({5.f, 5.f}, 0.f, std::move(c), o);
    e.setMoveSpeedAllDirectons(speed);
    e.setTurnSpeedAlldirections(turnSpeed);
    return e;
  }

  void press(EntityAction a) { input.setKeyDown(a, true); }

  // Must be declared before `player`, which is built from them.
  ScriptedInput input;
  PlayerBehaviorController *controller = nullptr;
  Entity player;
};

} // namespace

TEST_F(PlayerControllerTest, NoKeysKeepsThePosition) {
  vec2f intent = player.process(dt);

  EXPECT_EQ(intent, (vec2f{5.f, 5.f}));
}

TEST_F(PlayerControllerTest, ForwardMovesAlongSinCosOfTheAngle) {
  const float angle = 0.5f;
  player.setTransform({{5.f, 5.f}, angle});
  press(EntityAction::FORWARD);

  vec2f intent = player.process(dt);

  EXPECT_EQ(intent, (vec2f{5.f + std::sin(angle) * step,
                           5.f + std::cos(angle) * step}));
}

TEST_F(PlayerControllerTest, BackwardIsTheOppositeOfForward) {
  const float angle = 0.5f;
  player.setTransform({{5.f, 5.f}, angle});
  press(EntityAction::BACKWARD);

  vec2f intent = player.process(dt);

  EXPECT_EQ(intent, (vec2f{5.f - std::sin(angle) * step,
                           5.f - std::cos(angle) * step}));
}

TEST_F(PlayerControllerTest, StrafeIsPerpendicularToForward) {
  // Facing +y (angle 0): right is +x, left is -x
  press(EntityAction::STRAFE_RIGHT);
  EXPECT_EQ(player.process(dt), (vec2f{5.f + step, 5.f}));

  input.setKeyDown(EntityAction::STRAFE_RIGHT, false);
  press(EntityAction::STRAFE_LEFT);
  EXPECT_EQ(player.process(dt), (vec2f{5.f - step, 5.f}));
}

TEST_F(PlayerControllerTest, TurningChangesTheAngleAndNotThePosition) {
  press(EntityAction::TURN_RIGHT);
  vec2f intent = player.process(dt);
  EXPECT_NEAR(player.transform().angle, turnSpeed * dt, 1e-6f);
  EXPECT_EQ(intent, (vec2f{5.f, 5.f}));

  input.setKeyDown(EntityAction::TURN_RIGHT, false);
  press(EntityAction::TURN_LEFT);
  player.process(dt);
  EXPECT_NEAR(player.transform().angle, 0.f, 1e-6f);
}

TEST_F(PlayerControllerTest, ShootFiresOnTheFirstPressAndNotifiesTheObserver) {
  RecordingShootObserver shots;
  controller->setShootObserver(&shots);
  press(EntityAction::SHOOT);

  player.process(dt);

  EXPECT_TRUE(player.shooting());
  EXPECT_EQ(shots.shots, 1);
}

TEST_F(PlayerControllerTest, ShootDoesNotFireAgainWithinTheCooldown) {
  RecordingShootObserver shots;
  controller->setShootObserver(&shots);
  press(EntityAction::SHOOT);
  player.process(dt); // shot, cooldown 0.3 s

  player.process(dt); // 0.1 s later
  EXPECT_FALSE(player.shooting());
  player.process(dt); // 0.2 s later
  EXPECT_FALSE(player.shooting());

  EXPECT_EQ(shots.shots, 1);
}

TEST_F(PlayerControllerTest, ShootFiresAgainAfterTheCooldown) {
  RecordingShootObserver shots;
  controller->setShootObserver(&shots);
  press(EntityAction::SHOOT);
  player.process(dt);
  player.process(dt);
  player.process(dt);

  player.process(0.15f); // 0.35 s since the first shot

  EXPECT_TRUE(player.shooting());
  EXPECT_EQ(shots.shots, 2);
}

TEST_F(PlayerControllerTest, HitLowersHealthByTheAttackersDamageAndNotifies) {
  RecordingHealthObserver health;
  controller->setHealthObserver(&health);
  ControllerScript script;
  Entity attacker = makeEntity({6.f, 5.f}, 0.f, script);
  attacker.setDmg(35);

  player.onHit(attacker);

  EXPECT_EQ(player.health(), 65);
  EXPECT_EQ(health.values, (std::vector<int>{65}));
}

TEST_F(PlayerControllerTest, HealAddsHealthAndNotifies) {
  RecordingHealthObserver health;
  controller->setHealthObserver(&health);
  player.setHealth(50);

  controller->heal(player, 15);

  EXPECT_EQ(player.health(), 65);
  EXPECT_EQ(health.values, (std::vector<int>{65}));
}

TEST_F(PlayerControllerTest, HealIsCappedAtMaxHealth) {
  RecordingHealthObserver health;
  controller->setHealthObserver(&health);
  player.setHealth(95);

  controller->heal(player, 15);

  EXPECT_EQ(player.health(), 100);
  EXPECT_EQ(health.values, (std::vector<int>{100}));
}

TEST_F(PlayerControllerTest, HealDoesNotReviveADeadPlayer) {
  RecordingHealthObserver health;
  controller->setHealthObserver(&health);
  player.setHealth(0);

  controller->heal(player, 15);

  EXPECT_EQ(player.health(), 0);
  EXPECT_TRUE(health.values.empty());
}
