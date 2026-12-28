// MI-használat: ez a fájl Claude Code segítségével készült.
// A hallgató felülvizsgálta és átdolgozta; sorszintű elkülönítés nem lehetséges. Lásd: szakdolgozat 3.13.
// Integration tests for SceneBuilder: the builder, the map generator, the
// entities, the controllers and texture loading working together. The builder
// uses the tiny fixture textures and the same enemy archetypes as
// TextQuestCore (only the textures differ).
#include "GameSpecific/Game/Difficulty.h"
#include "GameSpecific/Game/SceneBuilder.h"
#include "ScriptedInput.h"
#include "TestArchetypes.h"
#include "TestHelpers.h"
#include <filesystem>
#include <fstream>
#include <gtest/gtest.h>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

constexpr int mapSize = 50;

class SceneBuilderTest : public ::testing::Test {
protected:
  SceneBuilderTest() : builder(input, textureRoot) {
    registerTestArchetypes(builder);
  }

  // Entities other than the player.
  static std::vector<const Entity *> enemiesOf(const SceneManager &scene) {
    std::vector<const Entity *> out;
    for (const Entity &e : scene.entities())
      if (!e.isPlayer())
        out.push_back(&e);
    return out;
  }

  static int bossCount(const SceneManager &scene) {
    int n = 0;
    for (const Entity *e : enemiesOf(scene))
      n += e->health() == demonHp;
    return n;
  }

  ScriptedInput input;
  SceneBuilder builder;
};

namespace fs = std::filesystem;

class SceneBuilderDamageTest : public ::testing::Test {
protected:
  // Dummy archetypes and dummy wall textures, so the expected numbers do not
  // depend on the shared test archetypes.
  void SetUp() override {
    root = fs::temp_directory_path() / "tq-scenebuilder-test";
    for (const char *name : {"wall", "tnt"}) {
      fs::create_directories(root / name);
      std::ofstream(root / name / "lv0.txt") << "x\n";
    }
  }
  void TearDown() override { fs::remove_all(root); }

  static EnemyArchetype dummy(int health, float damage) {
    EnemyArchetype a{};
    a.textures = {"x\n"};
    a.health = health;
    a.damage = damage;
    return a;
  }

  fs::path root;
  ScriptedInput input;
};

} // namespace

TEST_F(SceneBuilderTest, RegisteringADuplicateArchetypeKeyThrows) {
  // Arrange: "ghoul" is already registered by the fixture.
  EnemyArchetype again = ghoulArchetype(builder);
  // Act / Assert
  EXPECT_THROW(builder.registerEnemyArchetype("ghoul", again),
               std::invalid_argument);
}

TEST_F(SceneBuilderTest, LoadTextureVecOfAMissingDirectoryThrows) {
  EXPECT_THROW(builder.loadTextureVec("no_such_texture"),
               std::filesystem::filesystem_error);
}

TEST_F(SceneBuilderTest, LoadTextureVecReturnsEightVariantsBrightestFirst) {
  // Act
  std::vector<std::string> variants = builder.loadTextureVec("wall");
  // Assert: variant i of the fixture is filled with testShades[i].
  ASSERT_EQ(variants.size(), 8u);
  for (size_t i = 0; i < variants.size(); ++i)
    EXPECT_EQ(variants[i][0], testShades[i]) << "variant " << i;
}

TEST_F(SceneBuilderTest, BuildWithoutTheEnemyArchetypesThrows) {
  // Arrange: a builder where nothing was registered.
  SceneBuilder bare(input, textureRoot);
  // Act / Assert
  EXPECT_THROW(bare.build(42, NORMAL, 1), std::out_of_range);
}

TEST_F(SceneBuilderTest, BuildMakesAFiftyByFiftyMapWithWallBorder) {
  // Act
  SceneBuilder::BuiltScene built = builder.build(42, NORMAL, 1);
  // Assert
  const SceneManager &scene = *built.scene;
  ASSERT_TRUE(scene.isMapAvailable());
  EXPECT_EQ(scene.mapWidth(), mapSize);
  EXPECT_EQ(scene.mapHeight(), mapSize);
  for (int i = 0; i < mapSize; ++i) {
    EXPECT_TRUE(scene.isWall(i, 0));
    EXPECT_TRUE(scene.isWall(i, mapSize - 1));
    EXPECT_TRUE(scene.isWall(0, i));
    EXPECT_TRUE(scene.isWall(mapSize - 1, i));
  }
}

TEST_F(SceneBuilderTest, EntityZeroIsThePlayerWithFullHealth) {
  // Act
  SceneBuilder::BuiltScene built = builder.build(42, NORMAL, 1);
  // Assert
  const Entity &player = built.scene->entityAtId(0);
  EXPECT_TRUE(player.isPlayer());
  EXPECT_EQ(player.health(), 100);
  EXPECT_EQ(player.health(), builder.playerMaxHp());
  EXPECT_NE(built.playerCtrl, nullptr);
  for (const Entity *e : enemiesOf(*built.scene))
    EXPECT_GT(e->health(), 0);
}

TEST_F(SceneBuilderTest, PlayerStartsOnAFloorCell) {
  // Act
  SceneBuilder::BuiltScene built = builder.build(42, NORMAL, 1);
  // Assert
  vec2f p = built.scene->entityAtId(0).transform().position;
  EXPECT_FALSE(built.scene->isWall(static_cast<int>(p.x),
                                   static_cast<int>(p.y)));
}

TEST_F(SceneBuilderTest, CameraFollowsEntityZeroWithNinetyDegreeFov) {
  // Act
  SceneBuilder::BuiltScene built = builder.build(42, NORMAL, 1);
  // Assert: the same Transform object, not a copy of it.
  EXPECT_EQ(&built.scene->cameraFollow(),
            &built.scene->entityAtId(0).transform());
  EXPECT_NEAR(built.scene->camera().fovDegrees(), 90.f, 1e-3f);
}

TEST_F(SceneBuilderTest, OneBossRoomSpawnsOneBossAndANonNullBossController) {
  for (unsigned int seed = 1; seed <= 30; ++seed) {
    SCOPED_TRACE(seed);
    // Act
    SceneBuilder::BuiltScene built = builder.build(seed, NORMAL, 1);
    // Assert
    EXPECT_EQ(bossCount(*built.scene), 1);
    EXPECT_NE(built.enemyCtrl, nullptr);
  }
}

TEST_F(SceneBuilderTest, ZeroBossRoomsSpawnsNoBossAndANullBossController) {
  for (unsigned int seed = 1; seed <= 30; ++seed) {
    SCOPED_TRACE(seed);
    // Act
    SceneBuilder::BuiltScene built = builder.build(seed, NORMAL, 0);
    // Assert: the player is still entity 0 and the scene is otherwise intact.
    EXPECT_EQ(bossCount(*built.scene), 0);
    EXPECT_EQ(built.enemyCtrl, nullptr);
    EXPECT_NE(built.playerCtrl, nullptr);
    EXPECT_TRUE(built.scene->entityAtId(0).isPlayer());
  }
}

TEST_F(SceneBuilderTest, SameSeedGivesSameMapAndEntityPositions) {
  // Act
  SceneBuilder::BuiltScene a = builder.build(1234, NORMAL, 1);
  SceneBuilder::BuiltScene b = builder.build(1234, NORMAL, 1);
  // Assert: wall layout (the wall theme characters are not observable through
  // the public API with the fixture textures, which are identical per theme).
  for (int y = 0; y < mapSize; ++y)
    for (int x = 0; x < mapSize; ++x)
      ASSERT_EQ(a.scene->isWall(x, y), b.scene->isWall(x, y))
          << "cell " << x << "," << y;
  ASSERT_EQ(a.scene->entities().size(), b.scene->entities().size());
  for (size_t i = 0; i < a.scene->entities().size(); ++i) {
    SCOPED_TRACE(i);
    const Entity &ea = a.scene->entities()[i];
    const Entity &eb = b.scene->entities()[i];
    EXPECT_EQ(ea.transform().position, eb.transform().position);
    EXPECT_EQ(ea.health(), eb.health());
  }
}

TEST_F(SceneBuilderTest, DifferentSeedsGiveDifferentMaps) {
  // Act
  SceneBuilder::BuiltScene a = builder.build(1, NORMAL, 1);
  SceneBuilder::BuiltScene b = builder.build(2, NORMAL, 1);
  // Assert
  int differing = 0;
  for (int y = 0; y < mapSize; ++y)
    for (int x = 0; x < mapSize; ++x)
      differing += a.scene->isWall(x, y) != b.scene->isWall(x, y);
  EXPECT_GT(differing, 0);
}

TEST_F(SceneBuilderTest, ProcessingDoesNotEndTheSceneWhileEnemiesLive) {
  // Arrange
  SceneBuilder::BuiltScene built = builder.build(42, NORMAL, 1);
  // Act
  built.scene->process(1.f / 60.f);
  // Assert
  EXPECT_FALSE(built.scene->sceneOver());
  EXPECT_FALSE(built.scene->playerWon());
}

TEST_F(SceneBuilderTest, KillingEveryEnemyWinsTheScene) {
  // Arrange
  SceneBuilder::BuiltScene built = builder.build(42, NORMAL, 1);
  SceneManager &scene = *built.scene;
  ASSERT_FALSE(enemiesOf(scene).empty());
  for (int id = 1; id < static_cast<int>(scene.entities().size()); ++id)
    scene.entityAtId(id).setHealth(0);
  // Act
  scene.process(1.f / 60.f);
  // Assert
  EXPECT_TRUE(scene.sceneOver());
  EXPECT_TRUE(scene.playerWon());
}

TEST_F(SceneBuilderDamageTest, SpawnedEnemiesGetTheirDifficultyScaledDamage) {
  SceneBuilder builder(input, root.string());
  builder.registerEnemyArchetype("ghoul", dummy(100, 10.f));
  builder.registerEnemyArchetype("demon", dummy(200, 30.f));

  /* HARD (relevant fields):
   * enemyDamage *= 1.5,
   * enemyHealth *= 1.5,
   * viewDistance = 1.25,
   * enemyDensity = 0.012 NOT SCALAR
   */
  auto built = builder.build(42, HARD, 1);

  int ghouls = 0;
  int demons = 0;
  for (const Entity &listed : built.scene->entities()) {
    if (listed.isPlayer())
      continue;
    const Entity &enemy = built.scene->entityAtId(listed.ID());
    SCOPED_TRACE("entity id " + std::to_string(enemy.ID()));
    if (enemy.health() == 150) {
      ++ghouls;
      EXPECT_EQ(enemy.dmg(), 15);
    } else {
      ++demons;
      EXPECT_EQ(enemy.health(), 300);
      EXPECT_EQ(enemy.dmg(), 45);
    }
  }
  EXPECT_GT(ghouls, 0);
  EXPECT_EQ(demons, 1);
}

TEST_F(SceneBuilderDamageTest, HittingThePlayerSubtractsTheEnemysOwnDamage) {
  SceneBuilder builder(input, root.string());
  builder.registerEnemyArchetype("ghoul", dummy(100, 10.f));
  builder.registerEnemyArchetype("demon", dummy(200, 30.f));

  auto built = builder.build(42, NORMAL, 1);

  Entity &player = built.scene->entityAtId(0);
  int ghouls = 0;
  int demons = 0;
  for (int id = 1; id < static_cast<int>(built.scene->entities().size());
       ++id) {
    Entity &enemy = built.scene->entityAtId(id);
    SCOPED_TRACE("entity id " + std::to_string(id));
    const bool demon = enemy.health() == 200;
    (demon ? demons : ghouls)++;
    player.setHealth(1000);

    player.onHit(enemy);

    EXPECT_EQ(player.health(), 1000 - (demon ? 30 : 10));
  }
  EXPECT_GT(ghouls, 0);
  EXPECT_EQ(demons, 1);
}

TEST_F(SceneBuilderTest, KillingASpawnedEnemyHealsByTheDifficultyScaledAmount) {
  struct Case {
    const char *name;
    Difficulty difficulty;
    int bossHp;
    int ghoulHeal;
    int bossHeal;
  };
  // Base heals are 15 and 50; the scaled values are truncated.
  const Case cases[] = {{"EASY", EASY, 375, 18, 62},
                        {"NORMAL", NORMAL, 500, 15, 50},
                        {"HARD", HARD, 750, 13, 45}};

  for (const Case &c : cases) {
    SCOPED_TRACE(c.name);
    SceneBuilder::BuiltScene built = builder.build(42, c.difficulty, 1);
    SceneManager &scene = *built.scene;
    Entity &player = scene.entityAtId(0);
    player.setDmg(10000);

    int ghouls = 0;
    int bosses = 0;
    for (int id = 1; id < static_cast<int>(scene.entities().size()); ++id) {
      Entity &enemy = scene.entityAtId(id);
      const bool boss = enemy.health() == c.bossHp;
      (boss ? bosses : ghouls)++;
      player.setHealth(1);

      enemy.onHit(player);

      EXPECT_EQ(player.health(), 1 + (boss ? c.bossHeal : c.ghoulHeal))
          << "entity id " << id;
    }
    EXPECT_GT(ghouls, 0);
    EXPECT_EQ(bosses, 1);
  }
}
