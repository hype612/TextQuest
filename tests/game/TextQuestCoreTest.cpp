// MI-használat: ez a fájl Claude Code segítségével készült.
// A hallgató felülvizsgálta és átdolgozta; sorszintű elkülönítés nem lehetséges. Lásd: szakdolgozat 3.13.
// System-level tests for TextQuestCore::run: the menus, the seed file, scene
// start, retry and quit, driven by keys scripted per input poll. The engine,
// scene, HUD and menus are real; only the terminal is replaced. The seed file
// is a temp file and the textures are the fixtures, so nothing in the repo
// root is touched.
#include "Core.h"
#include "FakeRenderer.h"
#include "GameSpecific/Game/Difficulty.h"
#include "GameSpecific/Game/SceneBuilder.h"
#include "GameSpecific/Game/TextQuestCore.h"
#include "ScriptedInput.h"
#include "TestArchetypes.h"
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <gtest/gtest.h>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

class TextQuestCoreTest : public ::testing::Test {
protected:
  // The engine owns both fakes, the raw pointers only observe them.
  TextQuestCoreTest()
      : renderer(new FakeRenderer(80, 24)), input(new ScriptedInput()),
        engine(std::unique_ptr<IRenderer>(renderer),
               std::unique_ptr<IInputHandler>(input)),
        seedFile(std::filesystem::temp_directory_path() /
                 (std::string("tq_seed_") +
                  ::testing::UnitTest::GetInstance()->current_test_info()->name() +
                  ".txt")) {
    std::filesystem::remove(seedFile);
  }
  ~TextQuestCoreTest() override { std::filesystem::remove(seedFile); }

  std::unique_ptr<TextQuestCore> makeGame() {
    return std::make_unique<TextQuestCore>(engine, textureRoot,
                                           seedFile.string());
  }

  // `keys[n]` are the keys that read as pressed during poll n (1 is the first
  // update). `extra` runs inside each poll, after the keys are set, and may
  // reach into the running scene.
  void script(std::map<int, std::string> keys,
              std::function<void(int)> extra = {}) {
    input->onReceive = [this, keys, extra](int poll) {
      for (char k : held)
        input->releaseRaw(k);
      held.clear();
      if (auto it = keys.find(poll); it != keys.end())
        for (char k : it->second) {
          input->pressRaw(k);
          held.push_back(k);
        }
      if (extra)
        extra(poll);
    };
  }

  void writeSeedFile(const std::string &text) {
    std::ofstream(seedFile) << text;
  }

  std::optional<unsigned int> readSeedFile() const {
    std::ifstream file(seedFile);
    unsigned int seed;
    if (file >> seed)
      return seed;
    return std::nullopt;
  }

  SceneManager &scene() { return engine.sceneMan(); }

  // What tells two levels apart: the wall layout and where the entities are.
  struct Level {
    std::vector<bool> walls;
    std::vector<vec2f> positions;
    bool operator==(const Level &) const = default;
  };

  Level snapshot() {
    Level level;
    for (int y = 0; y < scene().mapHeight(); ++y)
      for (int x = 0; x < scene().mapWidth(); ++x)
        level.walls.push_back(scene().isWall(x, y));
    for (const Entity &e : scene().entities())
      level.positions.push_back(e.transform().position);
    return level;
  }

  void killEnemies() {
    for (int id = 1; id < static_cast<int>(scene().entities().size()); ++id)
      scene().entityAtId(id).setHealth(0);
  }

  FakeRenderer *renderer;
  ScriptedInput *input;
  GameEngine engine;
  std::filesystem::path seedFile;
  std::string held;
};

} // namespace

TEST_F(TextQuestCoreTest, AMissingTextureRootMakesConstructionThrow) {
  EXPECT_THROW(TextQuestCore(engine, "no/such/textures/", seedFile.string()),
               std::filesystem::filesystem_error);
}

// =============
//  Leaving through the menus
// =============

TEST_F(TextQuestCoreTest, ExitInTheStartMenuEndsTheRunWithoutAScene) {
  script({{1, "3"}});
  makeGame()->run();
  EXPECT_FALSE(std::filesystem::exists(seedFile));
  EXPECT_THROW(scene(), std::logic_error);
}

TEST_F(TextQuestCoreTest, QuittingTheDifficultyMenuEndsTheRunWithoutASeed) {
  script({{1, "1"}, {2, "x"}});
  makeGame()->run();
  EXPECT_FALSE(std::filesystem::exists(seedFile));
  EXPECT_THROW(scene(), std::logic_error);
}

// =============
//  Starting a game
// =============

TEST_F(TextQuestCoreTest, NewGameSavesTheSeedAndBuildsTheChosenDifficulty) {
  // Arrange: new game, Easy, then quit one frame into the game.
  script({{1, "1"}, {2, "1"}, {4, "x"}});
  // Act
  makeGame()->run();
  // Assert
  std::optional<unsigned int> seed = readSeedFile();
  ASSERT_TRUE(seed.has_value());
  EXPECT_GT(*seed, 0u);
  ASSERT_GT(scene().entities().size(), 1u);
  EXPECT_TRUE(scene().entityAtId(0).isPlayer());
  EXPECT_FALSE(scene().sceneOver());
  // Easy scales enemy health by 0.75: ghoul 100 -> 75, demon 500 -> 375.
  for (size_t i = 1; i < scene().entities().size(); ++i) {
    int hp = scene().entityAtId(static_cast<int>(i)).health();
    EXPECT_TRUE(hp == 75 || hp == 375) << "enemy " << i << " has " << hp;
  }
}

TEST_F(TextQuestCoreTest, ReplayLastSeedBuildsTheSavedMapAndKeepsTheFile) {
  // Arrange
  writeSeedFile("42\n");
  script({{1, "2"}, {2, "2"}, {4, "x"}});
  // Act
  makeGame()->run();
  // Assert: same scene as building seed 42 on Normal directly
  EXPECT_EQ(readSeedFile(), std::optional<unsigned int>(42u));
  SceneBuilder builder(*input, textureRoot);
  registerTestArchetypes(builder);
  SceneBuilder::BuiltScene expected = builder.build(42, NORMAL, 1);
  ASSERT_EQ(scene().entities().size(), expected.scene->entities().size());
  for (size_t i = 0; i < scene().entities().size(); ++i) {
    const Entity &got = scene().entities()[i];
    const Entity &want = expected.scene->entities()[i];
    EXPECT_EQ(got.transform().position, want.transform().position) << i;
    EXPECT_EQ(got.health(), want.health()) << i;
  }
}

TEST_F(TextQuestCoreTest, WithoutASeedFileTheReplayOptionDoesNothing) {
  // Arrange: '2' is pressed first and must be ignored; '3' exits on poll 3.
  script({{1, "2"}, {3, "3"}});
  // Act
  makeGame()->run();
  // Assert
  EXPECT_EQ(input->receiveCount, 3);
  EXPECT_TRUE(renderer->showed("Replay last seed (none saved)"));
  EXPECT_FALSE(std::filesystem::exists(seedFile));
}

TEST_F(TextQuestCoreTest, AGarbageSeedFileCountsAsNoSavedSeed) {
  writeSeedFile("not a number\n");
  script({{1, "2"}, {3, "3"}});
  makeGame()->run();
  EXPECT_EQ(input->receiveCount, 3);
  EXPECT_TRUE(renderer->showed("Replay last seed (none saved)"));
}

// =============
//  End of a game
// =============

TEST_F(TextQuestCoreTest, DyingShowsTheEndScreenAndRetryReplaysTheSameSeed) {
  // Arrange: replay seed 42 on Normal. Poll 3 is the first frame of the game:
  // the player dies there. Poll 5 presses r on the end screen, poll 7 quits
  // in the fresh scene.
  writeSeedFile("42\n");
  std::vector<vec2f> firstPositions;
  script({{1, "2"}, {2, "2"}, {5, "r"}, {7, "x"}}, [&](int poll) {
    if (poll == 3) {
      for (const Entity &e : scene().entities())
        firstPositions.push_back(e.transform().position);
      scene().entityAtId(0).setHealth(0);
    }
  });
  // Act
  makeGame()->run();
  // Assert: the end screen was shown, then the scene was rebuilt
  EXPECT_TRUE(renderer->showed("YOU DIED"));
  EXPECT_FALSE(renderer->showed("YOU WON"));
  EXPECT_FALSE(scene().sceneOver());
  EXPECT_EQ(scene().entityAtId(0).health(), 100);
  ASSERT_EQ(scene().entities().size(), firstPositions.size());
  for (size_t i = 0; i < firstPositions.size(); ++i)
    EXPECT_EQ(scene().entities()[i].transform().position, firstPositions[i])
        << i;
  EXPECT_EQ(readSeedFile(), std::optional<unsigned int>(42u));
}

TEST_F(TextQuestCoreTest, KillingEveryEnemyShowsYouWonAndXQuits) {
  // Arrange
  writeSeedFile("42\n");
  script({{1, "2"}, {2, "2"}, {5, "x"}}, [&](int poll) {
    if (poll == 3)
      for (int id = 1; id < static_cast<int>(scene().entities().size()); ++id)
        scene().entityAtId(id).setHealth(0);
  });
  // Act
  makeGame()->run();
  // Assert
  EXPECT_TRUE(renderer->showed("YOU WON"));
  EXPECT_FALSE(renderer->showed("YOU DIED"));
  EXPECT_TRUE(scene().sceneOver());
  EXPECT_TRUE(scene().playerWon());
}

TEST_F(TextQuestCoreTest, TheEndScreenIsShownOnlyOncePerScene) {
  // Arrange: dying, then 20 more frames on the end screen without pressing r
  writeSeedFile("42\n");
  script({{1, "2"}, {2, "2"}, {25, "x"}}, [&](int poll) {
    if (poll == 3)
      scene().entityAtId(0).setHealth(0);
  });
  // Act
  makeGame()->run();
  // Assert: one box was created for it, on top of the menus' and the HUD's
  int boxesWithResult = 0;
  for (const auto &c : renderer->regions)
    for (const std::string &line : c.content)
      boxesWithResult += line.find("YOU DIED") != std::string::npos;
  EXPECT_EQ(boxesWithResult, 1);
}

// =============
//  Level progression
// =============

// In these, a win or a death scripted in a poll takes effect in that same
// frame, and the level started by c or r is live from the poll after the key.

TEST_F(TextQuestCoreTest, RestartingAfterADeathGivesTheSameSeriesOfLevels) {
  // Arrange: win levels 1 and 2, die on level 3, restart and do it again.
  writeSeedFile("42\n");
  std::vector<Level> first, second;
  script({{1, "2"},
          {2, "2"},
          {4, "c"},
          {6, "c"},
          {8, "r"},
          {10, "c"},
          {12, "c"},
          {15, "x"}},
         [&](int poll) {
           if (poll == 3 || poll == 5) {
             first.push_back(snapshot());
             killEnemies();
           }
           if (poll == 7) {
             first.push_back(snapshot());
             scene().entityAtId(0).setHealth(0);
           }
           if (poll == 9 || poll == 11) {
             // Combat randomness must not leak into the next map.
             for (int i = 0; i < 7; ++i)
               std::rand();
             second.push_back(snapshot());
             killEnemies();
           }
           if (poll == 13)
             second.push_back(snapshot());
         });
  // Act
  makeGame()->run();
  // Assert
  ASSERT_EQ(first.size(), 3u);
  ASSERT_EQ(second.size(), 3u);
  for (size_t i = 0; i < first.size(); ++i)
    EXPECT_TRUE(first[i] == second[i]) << "level " << i + 1;
  EXPECT_FALSE(first[0] == first[1]);
  EXPECT_FALSE(first[1] == first[2]);
  EXPECT_FALSE(first[0] == first[2]);
  EXPECT_EQ(readSeedFile(), std::optional<unsigned int>(42u));
}

TEST_F(TextQuestCoreTest, HealthCarriesOverLevelsAndADeathResetsIt) {
  // Arrange
  writeSeedFile("42\n");
  std::vector<int> startHealth;
  script({{1, "2"}, {2, "2"}, {4, "c"}, {6, "c"}, {8, "r"}, {10, "x"}},
         [&](int poll) {
           if (poll == 3 || poll == 5 || poll == 7 || poll == 9)
             startHealth.push_back(scene().entityAtId(0).health());
           if (poll == 3 || poll == 5) {
             scene().entityAtId(0).setHealth(poll == 3 ? 60 : 40);
             killEnemies();
           }
           if (poll == 7)
             scene().entityAtId(0).setHealth(0);
         });
  // Act
  makeGame()->run();
  // Assert
  EXPECT_EQ(startHealth, (std::vector<int>{100, 60, 40, 100}));
}

TEST_F(TextQuestCoreTest, RetryDoesNothingAfterAWin) {
  // Arrange
  writeSeedFile("42\n");
  script({{1, "2"}, {2, "2"}, {5, "r"}, {8, "x"}}, [&](int poll) {
    if (poll == 3)
      killEnemies();
  });
  // Act
  makeGame()->run();
  // Assert: still on the won scene
  EXPECT_TRUE(scene().sceneOver());
  EXPECT_TRUE(scene().playerWon());
}

TEST_F(TextQuestCoreTest, ContinueDoesNothingAfterADeath) {
  // Arrange
  writeSeedFile("42\n");
  Level died;
  script({{1, "2"}, {2, "2"}, {5, "c"}, {8, "x"}}, [&](int poll) {
    if (poll == 3) {
      died = snapshot();
      scene().entityAtId(0).setHealth(0);
    }
  });
  // Act
  makeGame()->run();
  // Assert: still on the lost level, not a new one
  EXPECT_TRUE(snapshot() == died);
  EXPECT_TRUE(scene().sceneOver());
  EXPECT_EQ(scene().entityAtId(0).health(), 0);
}

TEST_F(TextQuestCoreTest, DyingTogetherWithTheLastEnemyCountsAsADeath) {
  // Arrange: c must be ignored on poll 5, r must restart on poll 7.
  writeSeedFile("42\n");
  bool stillOverAfterContinue = false;
  script({{1, "2"}, {2, "2"}, {5, "c"}, {7, "r"}, {9, "x"}}, [&](int poll) {
    if (poll == 3) {
      scene().entityAtId(0).setHealth(0);
      killEnemies();
    }
    if (poll == 6)
      stillOverAfterContinue = scene().sceneOver();
  });
  // Act
  makeGame()->run();
  // Assert
  EXPECT_TRUE(renderer->showed("YOU DIED"));
  EXPECT_FALSE(renderer->showed("YOU WON"));
  EXPECT_TRUE(stillOverAfterContinue);
  EXPECT_FALSE(scene().sceneOver());
  EXPECT_EQ(scene().entityAtId(0).health(), 100);
}
