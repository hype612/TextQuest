// Tests SceneBuilder through its public API only, with dummy archetypes and
// dummy wall textures, so no game assets are needed.
#include "GameSpecific/Game/SceneBuilder.h"
#include "ScriptedInput.h"
#include <filesystem>
#include <fstream>
#include <gtest/gtest.h>

namespace {

namespace fs = std::filesystem;

class SceneBuilderTest : public ::testing::Test {
protected:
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

TEST_F(SceneBuilderTest, SpawnedEnemiesGetTheirDifficultyScaledDamage) {
  SceneBuilder builder(input, root.string());
  builder.registerEnemyArchetype("ghoul", dummy(100, 10.f));
  builder.registerEnemyArchetype("demon", dummy(200, 30.f));

  /* HARD (relevant fields):
   * enemyDamage *= 1.5,
   * enemyHealth *= 1.5,
   * viewDistance = 1.25,
   * enemyDensity = 0.012 NOT SCALAR
   */
  auto built = builder.build(42, HARD);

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
