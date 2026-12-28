// MI-használat: ez a fájl Claude Code segítségével készült.
// A hallgató felülvizsgálta és átdolgozta; sorszintű elkülönítés nem lehetséges. Lásd: szakdolgozat 3.13.
// Integration tests for one GameEngine frame: GameEngine, SceneManager and
// UIManager working together, with FakeRenderer and ScriptedInput standing in
// for the terminal. The game owns the loop, so these tests call update(dt) and
// render(dt) themselves.
#include "Core.h"
#include "FakeRenderer.h"
#include "ScriptedInput.h"
#include "TestHelpers.h"
#include <gtest/gtest.h>
#include <memory>
#include <stdexcept>

namespace {

// Moves one dt along x on every tick, so the position shows which dt reached it.
class DtController : public IBehaviorController {
public:
  vec2f Tick(Entity &self, float delta) override {
    return self.transform().position + vec2f{delta, 0.f};
  }
};

const vec2f start{4.5f, 4.5f};

// A 9x9 room with one DtController entity that the camera follows.
std::unique_ptr<SceneManager> makeScene() {
  auto scene = std::make_unique<SceneManager>();
  loadMap(*scene, room(9, 9));
  std::vector<std::string> variants = shadingVariants();
  scene->uploadTextureVecForWall('#', variants);
  Entity e = makeEntity(start, 0.f, std::make_unique<DtController>());
  scene->AddEntity(e);
  scene->setCameraFollow(scene->entityAtId(0).transform());
  return scene;
}

class GameEngineFrame : public ::testing::Test {
protected:
  // The engine owns both fakes, the raw pointers only observe them.
  GameEngineFrame()
      : renderer(new FakeRenderer()), input(new ScriptedInput()),
        engine(std::unique_ptr<IRenderer>(renderer),
               std::unique_ptr<IInputHandler>(input)) {}

  FakeRenderer *renderer;
  ScriptedInput *input;
  GameEngine engine;
};

} // namespace

TEST(GameEngineConstruction, NullRendererThrows) {
  EXPECT_THROW(GameEngine(nullptr, std::make_unique<ScriptedInput>()),
               std::invalid_argument);
}

TEST(GameEngineConstruction, NullInputHandlerThrows) {
  EXPECT_THROW(GameEngine(std::make_unique<FakeRenderer>(), nullptr),
               std::invalid_argument);
}

TEST_F(GameEngineFrame, UpdateWithoutASceneDoesNotThrow) {
  EXPECT_NO_THROW(engine.update(0.016f));
}

TEST_F(GameEngineFrame, RenderWithoutASceneOnlyPrintsTheBuffer) {
  // Act
  engine.render(0.016f);
  // Assert
  EXPECT_EQ(renderer->printCount, 1);
  EXPECT_EQ(renderer->overwriteCount, 0);
}

TEST_F(GameEngineFrame, SetSceneTakesEffectAtTheNextUpdate) {
  // Arrange
  engine.setScene(makeScene());
  // Act / Assert: still pending, so nothing is drawn yet.
  engine.render(0.016f);
  EXPECT_EQ(renderer->overwriteCount, 0);
  engine.update(0.016f);
  engine.render(0.016f);
  EXPECT_EQ(renderer->overwriteCount, 1);
}

TEST_F(GameEngineFrame, RenderOverwritesTheBufferOncePerFrame) {
  // Arrange
  engine.setScene(makeScene());
  engine.update(0.016f);
  // Act
  engine.render(0.016f);
  engine.render(0.016f);
  engine.render(0.016f);
  // Assert
  EXPECT_EQ(renderer->overwriteCount, 3);
  EXPECT_EQ(renderer->printCount, 3);
}

TEST_F(GameEngineFrame, SceneWithoutACameraMakesTheNextUpdateThrow) {
  // Arrange
  auto scene = std::make_unique<SceneManager>();
  loadMap(*scene, room(9, 9));
  engine.setScene(std::move(scene));
  // Act / Assert
  EXPECT_THROW(engine.update(0.016f), std::runtime_error);
}

TEST_F(GameEngineFrame, SceneWithoutAMapMakesTheNextUpdateThrow) {
  // Arrange: a camera needs an entity to follow, but no map is uploaded.
  auto scene = std::make_unique<SceneManager>();
  Entity e = makeEntity(start, 0.f, std::make_unique<DtController>());
  scene->AddEntity(e);
  scene->setCameraFollow(scene->entityAtId(0).transform());
  engine.setScene(std::move(scene));
  // Act / Assert
  EXPECT_THROW(engine.update(0.016f), std::runtime_error);
}

TEST_F(GameEngineFrame, UpdateProcessesTheSceneWithTheGivenDt) {
  // Arrange
  auto owned = makeScene();
  SceneManager *scene = owned.get();
  engine.setScene(std::move(owned));
  // Act
  engine.update(0.25f);
  // Assert
  EXPECT_NEAR(scene->entityAtId(0).transform().position.x, start.x + 0.25f,
              1e-5f);
  // Act: a different dt moves it by that dt
  engine.update(0.5f);
  // Assert
  EXPECT_NEAR(scene->entityAtId(0).transform().position.x,
              start.x + 0.25f + 0.5f, 1e-5f);
}

TEST_F(GameEngineFrame, OnceTheSceneIsOverUpdateStopsProcessingIt) {
  // Arrange: the scene is won as soon as it is processed once.
  auto owned = makeScene();
  SceneManager *scene = owned.get();
  scene->setWinCondition([](const SceneManager &) { return true; });
  engine.setScene(std::move(owned));
  engine.update(0.25f);
  ASSERT_TRUE(scene->sceneOver());
  vec2f before = scene->entityAtId(0).transform().position;
  // Act
  engine.update(0.25f);
  engine.update(0.25f);
  // Assert
  EXPECT_EQ(scene->entityAtId(0).transform().position, before);
}

TEST_F(GameEngineFrame, OnceTheSceneIsOverRenderStillPrintsButDoesNotDraw) {
  // Arrange
  auto owned = makeScene();
  SceneManager *scene = owned.get();
  scene->setWinCondition([](const SceneManager &) { return true; });
  engine.setScene(std::move(owned));
  engine.update(0.25f);
  ASSERT_TRUE(scene->sceneOver());
  // Act
  engine.render(0.016f);
  engine.render(0.016f);
  // Assert: the last frame stays on screen, the buffer is only presented.
  EXPECT_EQ(renderer->overwriteCount, 0);
  EXPECT_EQ(renderer->printCount, 2);
}

TEST_F(GameEngineFrame, UpdatePollsTheInputOncePerFrame) {
  // Act
  engine.update(0.016f);
  engine.update(0.016f);
  // Assert
  EXPECT_EQ(input->receiveCount, 2);
}

TEST_F(GameEngineFrame, ApplyingASceneResetsTheInputStateOnce) {
  // Arrange
  input->setKeyDown(EntityAction::FORWARD, true);
  engine.update(0.016f);
  ASSERT_EQ(input->resetCount, 0);
  engine.setScene(makeScene());
  // Act
  engine.update(0.016f);
  engine.update(0.016f);
  // Assert: keys held from before the scene are dropped, only on the switch.
  EXPECT_EQ(input->resetCount, 1);
  EXPECT_FALSE(input->keyDown(EntityAction::FORWARD));
}

TEST_F(GameEngineFrame, SceneManBeforeAnySceneIsActiveThrows) {
  // Arrange: a pending scene is not active until the next update.
  EXPECT_THROW(engine.sceneMan(), std::logic_error);
  engine.setScene(makeScene());
  EXPECT_THROW(engine.sceneMan(), std::logic_error);
}

TEST_F(GameEngineFrame, SceneManReturnsTheActiveScene) {
  // Arrange
  auto owned = makeScene();
  SceneManager *scene = owned.get();
  engine.setScene(std::move(owned));
  // Act
  engine.update(0.016f);
  // Assert
  EXPECT_EQ(&engine.sceneMan(), scene);
}
