// MI-használat: ez a fájl Claude Code segítségével készült.
// A hallgató felülvizsgálta és átdolgozta; sorszintű elkülönítés nem lehetséges. Lásd: szakdolgozat 3.13.
// Integration tests for Menus: the modal screens run against a real
// GameEngine with FakeRenderer. The menu loops poll the input through
// GameEngine::update, so a test presses keys before the call or, with
// ScriptedInput::onReceive, on a chosen poll. What the player would see is
// read back from the overlay writes the FakeRenderer recorded.
#include "Core.h"
#include "FakeRenderer.h"
#include "GameSpecific/Game/Menus.h"
#include "ScriptedInput.h"
#include <algorithm>
#include <gtest/gtest.h>
#include <memory>
#include <string>
#include <vector>

namespace {

class MenusTest : public ::testing::Test {
protected:
  // The engine owns both fakes, the raw pointers only observe them.
  MenusTest()
      : renderer(new FakeRenderer(80, 24)), input(new ScriptedInput()),
        engine(std::unique_ptr<IRenderer>(renderer),
               std::unique_ptr<IInputHandler>(input)),
        menus(engine, engine.uiMan(), *input) {}

  // Presses `key` from the second poll on, so the menu is drawn once first.
  void pressOnSecondPoll(char key) {
    input->onReceive = [this, key](int poll) {
      if (poll == 2)
        input->pressRaw(key);
    };
  }

  // The line of the box the player reads, if one was written.
  bool wroteLine(const std::string &line) const {
    return std::any_of(
        renderer->regions.begin(), renderer->regions.end(), [&](const auto &c) {
          return std::find(c.content.begin(), c.content.end(), line) !=
                 c.content.end();
        });
  }

  FakeRenderer *renderer;
  ScriptedInput *input;
  GameEngine engine;
  Menus menus;
};

// Difficulty has no operator==; health and damage differ between the presets.
bool sameDifficulty(const Difficulty &a, const Difficulty &b) {
  return a.enemyHealth == b.enemyHealth && a.enemyDamage == b.enemyDamage;
}

} // namespace

// =============
//  Start menu
// =============

TEST_F(MenusTest, StartMenuKeyOneStartsANewGame) {
  input->pressRaw('1');
  EXPECT_EQ(menus.showStart(std::nullopt), Menus::MenuChoice::NEW_GAME);
}

TEST_F(MenusTest, StartMenuKeyTwoReplaysTheSavedSeed) {
  input->pressRaw('2');
  EXPECT_EQ(menus.showStart(12345u), Menus::MenuChoice::LAST_SEED);
}

TEST_F(MenusTest, StartMenuKeyTwoDoesNothingWithoutASavedSeed) {
  // Arrange: 2 is held from the first poll, 3 joins on the third.
  input->onReceive = [this](int poll) {
    if (poll == 1)
      input->pressRaw('2');
    if (poll == 3)
      input->pressRaw('3');
  };
  // Act / Assert: the menu is still open after '2' and ends only on '3'.
  EXPECT_EQ(menus.showStart(std::nullopt), Menus::MenuChoice::EXIT);
  EXPECT_EQ(input->receiveCount, 3);
}

TEST_F(MenusTest, StartMenuKeyThreeExits) {
  input->pressRaw('3');
  EXPECT_EQ(menus.showStart(std::nullopt), Menus::MenuChoice::EXIT);
}

TEST_F(MenusTest, StartMenuKeyXExits) {
  input->pressRaw('x');
  EXPECT_EQ(menus.showStart(99u), Menus::MenuChoice::EXIT);
}

TEST_F(MenusTest, StartMenuWaitsForAKeyAndKeepsRendering) {
  // Arrange
  pressOnSecondPoll('1');
  // Act
  menus.showStart(std::nullopt);
  // Assert: one frame was drawn before the key arrived
  EXPECT_EQ(input->receiveCount, 2);
  EXPECT_EQ(renderer->printCount, 1);
}

TEST_F(MenusTest, StartMenuShowsTheSavedSeed) {
  pressOnSecondPoll('3');
  menus.showStart(777u);
  EXPECT_TRUE(renderer->showed("TEXTQUEST"));
  EXPECT_TRUE(renderer->showed("Replay last seed: 777"));
}

TEST_F(MenusTest, StartMenuSaysWhenNoSeedIsSaved) {
  pressOnSecondPoll('3');
  menus.showStart(std::nullopt);
  EXPECT_TRUE(renderer->showed("Replay last seed (none saved)"));
}

TEST_F(MenusTest, StartMenuRemovesItsBoxWhenDone) {
  input->pressRaw('1');
  menus.showStart(std::nullopt);
  ASSERT_EQ(renderer->creates.size(), 1u);
  ASSERT_EQ(renderer->destroyed.size(), 1u);
  EXPECT_EQ(renderer->destroyed[0], renderer->creates[0].result);
}

// =============
//  Difficulty menu
// =============

TEST_F(MenusTest, DifficultyKeysPickEasyNormalAndHard) {
  const std::pair<char, Difficulty> picks[] = {
      {'1', EASY}, {'2', NORMAL}, {'3', HARD}};
  for (const auto &[key, expected] : picks) {
    SCOPED_TRACE(key);
    input->resetInputState();
    input->pressRaw(key);
    std::optional<Difficulty> picked = menus.showDifficulty();
    ASSERT_TRUE(picked.has_value());
    EXPECT_TRUE(sameDifficulty(*picked, expected));
  }
}

TEST_F(MenusTest, DifficultyMenuKeyXQuitsWithoutAPick) {
  input->pressRaw('x');
  EXPECT_FALSE(menus.showDifficulty().has_value());
}

TEST_F(MenusTest, DifficultyMenuShowsTheThreeChoicesAndRemovesItsBox) {
  pressOnSecondPoll('2');
  menus.showDifficulty();
  EXPECT_TRUE(renderer->showed("SELECT DIFFICULTY"));
  EXPECT_TRUE(renderer->showed("1) Easy"));
  EXPECT_TRUE(renderer->showed("2) Normal"));
  EXPECT_TRUE(renderer->showed("3) Hard"));
  EXPECT_EQ(renderer->destroyed.size(), 1u);
}

// =============
//  End screen
// =============

TEST_F(MenusTest, EndScreenShowsTheResultCenteredWithTheKeyHint) {
  // Act
  menus.showEnd(true);
  engine.render(0.f);
  // Assert: the writable width is 28, so "YOU WON" is padded by 10
  EXPECT_TRUE(wroteLine(std::string(10, ' ') + "YOU WON"));
  EXPECT_TRUE(wroteLine(std::string(2, ' ') + "c = continue    x = quit"));
}

TEST_F(MenusTest, EndScreenSaysYouDiedWhenTheGameIsLost) {
  menus.showEnd(false);
  engine.render(0.f);
  EXPECT_TRUE(renderer->showed("YOU DIED"));
  EXPECT_FALSE(renderer->showed("YOU WON"));
  EXPECT_TRUE(renderer->showed("r = retry    x = quit"));
  EXPECT_FALSE(renderer->showed("c = continue"));
}

TEST_F(MenusTest, EndScreenStaysUntilHideEndRemovesIt) {
  // Arrange
  menus.showEnd(true);
  ASSERT_EQ(renderer->creates.size(), 1u);
  EXPECT_TRUE(renderer->creates[0].allowOverlap); // it is drawn over the HUD
  EXPECT_TRUE(renderer->destroyed.empty());
  // Act
  menus.hideEnd();
  // Assert
  ASSERT_EQ(renderer->destroyed.size(), 1u);
  EXPECT_EQ(renderer->destroyed[0], renderer->creates[0].result);
}

TEST_F(MenusTest, ShowingTheEndScreenAgainReplacesTheOldBox) {
  menus.showEnd(true);
  menus.showEnd(false);
  EXPECT_EQ(renderer->creates.size(), 2u);
  EXPECT_EQ(renderer->destroyed.size(), 1u);
}

TEST_F(MenusTest, HideEndWithoutABoxDoesNothing) {
  menus.hideEnd();
  menus.showEnd(true);
  menus.hideEnd();
  menus.hideEnd();
  EXPECT_EQ(renderer->destroyed.size(), 1u);
}

TEST_F(MenusTest, EndScreenSurvivesTheRendererRejectingItsOverlay) {
  // Arrange
  renderer->rejectNext = true;
  // Act / Assert: nothing is shown, nothing throws, hideEnd has nothing to do
  EXPECT_NO_THROW(menus.showEnd(true));
  EXPECT_NO_THROW(menus.hideEnd());
  EXPECT_TRUE(renderer->destroyed.empty());
}
