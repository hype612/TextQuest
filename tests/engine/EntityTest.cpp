// Unit tests for Entity: the texture pass-throughs to TextureMapper and the
// position, angle and speed setters. The behavior hooks (collision, hit,
// visibility) are covered through EntityManager in EntityManagerTest.cpp.
#include "Entity.h"
#include "ScriptedController.h"
#include "TestHelpers.h"
#include <gtest/gtest.h>
#include <memory>
#include <string>

namespace {

// An entity with the 8 shading variants of a 4x4 texture; variant i is made
// of testShades[i].
Entity makeShadedEntity(ControllerScript &script) {
  return Entity(std::make_unique<ScriptedController>(script),
                Transform{{2.5f, 2.5f}, 0.f}, shadingVariants(), 100, 10, 0.2f,
                0.3f, false, 90.f, 10.f);
}

const EntityAction moveDirections[] = {
    EntityAction::FORWARD, EntityAction::BACKWARD, EntityAction::STRAFE_LEFT,
    EntityAction::STRAFE_RIGHT};
const EntityAction turnDirections[] = {EntityAction::TURN_LEFT,
                                       EntityAction::TURN_RIGHT};

} // namespace

// =============
//  Textures
// =============

TEST(Entity, TextureIsTheBrightestVariant) {
  ControllerScript s;
  Entity e = makeShadedEntity(s);

  EXPECT_EQ(e.texture(), shadingVariants()[0]);
}

TEST(Entity, ScaledTexUsesTheRequestedShadingVariant) {
  ControllerScript s;
  Entity e = makeShadedEntity(s);

  for (int i = 0; i < 8; ++i)
    EXPECT_EQ(e.scaledTex(2, 2, i)[0], testShades[i]) << "variant " << i;
}

TEST(Entity, TexColumnAtWithoutShadingSamplesTheBrightestVariant) {
  ControllerScript s;
  Entity e = makeShadedEntity(s);

  EXPECT_EQ(e.texColumnAt(4, 0.5f, 0, 4), "0000");
}

TEST(Entity, TexColumnAtSamplesTheRequestedShadingVariant) {
  ControllerScript s;
  Entity e = makeShadedEntity(s);

  for (int i = 0; i < 8; ++i)
    EXPECT_EQ(e.texColumnAt(4, 0.5f, 0, 4, i), std::string(4, testShades[i]))
        << "variant " << i;
}

TEST(Entity, TexColumnAtReturnsOnlyTheVisibleRows) {
  ControllerScript s;
  Entity e = makeShadedEntity(s);

  EXPECT_EQ(e.texColumnAt(8, 0.5f, 2, 5, 3).size(), 3u);
  EXPECT_TRUE(e.texColumnAt(8, 0.5f, 3, 3, 3).empty());
}

// =============
//  Position, angle
// =============

TEST(Entity, CollisionCooldownIsTwoTenthsOfASecond) {
  ControllerScript s;
  Entity e = makeShadedEntity(s);

  EXPECT_FLOAT_EQ(e.collisionCooldown(), 0.2f);
}

TEST(Entity, AddToXYAndAngleMoveTheTransform) {
  ControllerScript s;
  Entity e = makeShadedEntity(s);

  e.addToX(1.f);
  e.addToY(-0.5f);
  e.addToAngle(0.25f);

  EXPECT_EQ(e.transform().position, (vec2f{3.5f, 2.f}));
  EXPECT_FLOAT_EQ(e.transform().angle, 0.25f);
}

// =============
//  Speeds
// =============

TEST(Entity, SpeedsStartAtZero) {
  ControllerScript s;
  Entity e = makeShadedEntity(s);

  for (EntityAction a : moveDirections)
    EXPECT_FLOAT_EQ(e.moveSpeedOnDir(a), 0.f);
  for (EntityAction a : turnDirections)
    EXPECT_FLOAT_EQ(e.moveSpeedOnDir(a), 0.f);
}

TEST(Entity, SetMoveSpeedAllDirectionsLeavesTheTurnSpeedsAlone) {
  ControllerScript s;
  Entity e = makeShadedEntity(s);

  e.setMoveSpeedAllDirectons(3.f);

  for (EntityAction a : moveDirections)
    EXPECT_FLOAT_EQ(e.moveSpeedOnDir(a), 3.f);
  for (EntityAction a : turnDirections)
    EXPECT_FLOAT_EQ(e.moveSpeedOnDir(a), 0.f);
}

TEST(Entity, SetTurnSpeedAllDirectionsLeavesTheMoveSpeedsAlone) {
  ControllerScript s;
  Entity e = makeShadedEntity(s);

  e.setTurnSpeedAlldirections(2.f);

  for (EntityAction a : turnDirections)
    EXPECT_FLOAT_EQ(e.moveSpeedOnDir(a), 2.f);
  for (EntityAction a : moveDirections)
    EXPECT_FLOAT_EQ(e.moveSpeedOnDir(a), 0.f);
}

TEST(Entity, SetMoveSpeedOnDirectionChangesOnlyThatDirection) {
  ControllerScript s;
  Entity e = makeShadedEntity(s);
  e.setMoveSpeedAllDirectons(3.f);

  e.setMoveSpeedOnDirection(1.f, EntityAction::BACKWARD);

  EXPECT_FLOAT_EQ(e.moveSpeedOnDir(EntityAction::BACKWARD), 1.f);
  EXPECT_FLOAT_EQ(e.moveSpeedOnDir(EntityAction::FORWARD), 3.f);
  EXPECT_FLOAT_EQ(e.moveSpeedOnDir(EntityAction::STRAFE_LEFT), 3.f);
}

TEST(Entity, AddToMoveSpeedOnDirectionAddsToThatDirectionOnly) {
  ControllerScript s;
  Entity e = makeShadedEntity(s);
  e.setMoveSpeedAllDirectons(3.f);

  e.addToMoveSpeedOnDirection(0.5f, EntityAction::STRAFE_RIGHT);

  EXPECT_FLOAT_EQ(e.moveSpeedOnDir(EntityAction::STRAFE_RIGHT), 3.5f);
  EXPECT_FLOAT_EQ(e.moveSpeedOnDir(EntityAction::STRAFE_LEFT), 3.f);
}

TEST(Entity, AddToMoveSpeedAllDirectionsAddsToTheFourMovingDirections) {
  ControllerScript s;
  Entity e = makeShadedEntity(s);
  e.setMoveSpeedAllDirectons(3.f);
  e.setTurnSpeedAlldirections(2.f);

  e.addToMoveSpeedAllDirections(1.f);

  for (EntityAction a : moveDirections)
    EXPECT_FLOAT_EQ(e.moveSpeedOnDir(a), 4.f);
  for (EntityAction a : turnDirections)
    EXPECT_FLOAT_EQ(e.moveSpeedOnDir(a), 2.f);
}

TEST(Entity, AddToTurnSpeedAllDirectionsAddsToBothTurnDirections) {
  ControllerScript s;
  Entity e = makeShadedEntity(s);
  e.setMoveSpeedAllDirectons(3.f);
  e.setTurnSpeedAlldirections(2.f);

  e.addToTurnSpeedAlldirections(0.5f);

  for (EntityAction a : turnDirections)
    EXPECT_FLOAT_EQ(e.moveSpeedOnDir(a), 2.5f);
  for (EntityAction a : moveDirections)
    EXPECT_FLOAT_EQ(e.moveSpeedOnDir(a), 3.f);
}

TEST(Entity, ShootIsNotASpeedAndIsIgnoredBySetAndAdd) {
  ControllerScript s;
  Entity e = makeShadedEntity(s);

  e.setMoveSpeedOnDirection(5.f, EntityAction::SHOOT);
  e.addToMoveSpeedOnDirection(5.f, EntityAction::SHOOT);

  EXPECT_FLOAT_EQ(e.moveSpeedOnDir(EntityAction::SHOOT), 0.f);
}
