// MI-használat: ez a fájl Claude Code segítségével készült.
// A hallgató felülvizsgálta és átdolgozta; sorszintű elkülönítés nem lehetséges. Lásd: szakdolgozat 3.13.
// System test: the whole game headless. The real SceneBuilder, GameEngine,
// scene, entities, controllers and ray caster run against FakeRenderer and a
// scripted input, frame by frame like TextQuestCore::gameLoop does (update,
// then render). Only the terminal is replaced.
#include "Core.h"
#include "FakeRenderer.h"
#include "GameSpecific/Game/Difficulty.h"
#include "GameSpecific/Game/SceneBuilder.h"
#include "RecordingObservers.h"
#include "ScriptedInput.h"
#include "TestArchetypes.h"
#include <algorithm>
#include <gtest/gtest.h>
#include <memory>
#include <vector>

namespace {

constexpr float dt = 1.f / 60.f;
constexpr int frameCount = 600;
constexpr int mapSize = 50;
constexpr unsigned int seed = 42;

// `action` is held down for the frames [from, to).
struct Hold {
  EntityAction action;
  int from;
  int to;
};

// 2 s forward, 1 s turning right, 1.5 s of shooting (5 shots at the 0.3 s
// cooldown), 1.5 s strafing right, then 4 s of standing still.
const std::vector<Hold> script = {
    {EntityAction::FORWARD, 0, 120},
    {EntityAction::TURN_RIGHT, 120, 180},
    {EntityAction::SHOOT, 180, 270},
    {EntityAction::STRAFE_RIGHT, 270, 360},
};

class Playthrough : public ::testing::Test {
protected:
  // The engine owns both fakes, the raw pointers only observe them.
  Playthrough()
      : renderer(new FakeRenderer(80, 24)), input(new ScriptedInput()),
        engine(std::unique_ptr<IRenderer>(renderer),
               std::unique_ptr<IInputHandler>(input)),
        builder(*input, textureRoot) {
    registerTestArchetypes(builder);
    engine.enableDistanceShading(true);
    engine.setDistanceShadingThresholds({2.f, 4.f, 6.f, 8.f, 10.f, 12.f, 14.f});
    built = builder.build(seed, NORMAL, 1);
    built.playerCtrl->setShootObserver(&shots);
    scene = built.scene.get();
    engine.setScene(std::move(built.scene));
    // The first update applies the scene, which also resets the input state.
    engine.update(dt);
    engine.render(dt);
    for (const Entity &e : scene->entities())
      startHealth.push_back(e.health());
  }

  void frame() {
    engine.update(dt);
    engine.render(dt);
  }

  // The player never stands in a wall, living enemies stay inside the map and
  // nothing is healed above where it started.
  void checkInvariants() const {
    const std::deque<Entity> &entities = scene->entities();
    for (size_t i = 0; i < entities.size(); ++i) {
      const Entity &e = entities[i];
      vec2f p = e.transform().position;
      EXPECT_LE(e.health(), startHealth[i]) << "entity " << i;
      if (e.isPlayer()) {
        EXPECT_FALSE(scene->isWall(static_cast<int>(p.x), static_cast<int>(p.y)))
            << "player at " << p.x << "," << p.y;
      } else if (e.health() > 0) {
        EXPECT_FALSE(scene->isOutOfBounds(static_cast<int>(p.x),
                                         static_cast<int>(p.y)))
            << "entity " << i << " at " << p.x << "," << p.y;
      }
    }
  }

  std::vector<vec2f> positions() const {
    std::vector<vec2f> out;
    for (const Entity &e : scene->entities())
      out.push_back(e.transform().position);
    return out;
  }

  FakeRenderer *renderer;
  ScriptedInput *input;
  GameEngine engine;
  SceneBuilder builder;
  SceneBuilder::BuiltScene built;
  SceneManager *scene = nullptr; // owned by the engine
  RecordingShootObserver shots;
  std::vector<int> startHealth;
};

} // namespace

TEST_F(Playthrough, ScriptedSixHundredFramesKeepTheInvariantsAndDrawWalls) {
  // Arrange
  const vec2f startPos = scene->entityAtId(0).transform().position;
  const float startAngle = scene->entityAtId(0).transform().angle;
  ASSERT_GT(scene->entities().size(), 1u);
  bool drewAWall = false;
  // Act / Assert: the invariants hold after every frame.
  for (int f = 0; f < frameCount; ++f) {
    SCOPED_TRACE(f);
    for (const Hold &h : script)
      input->setKeyDown(h.action, f >= h.from && f < h.to);
    frame();
    ASSERT_NO_FATAL_FAILURE(checkInvariants());
    // Wall columns are drawn with the digits of the fixture textures.
    drewAWall = drewAWall ||
                std::any_of(renderer->lastBuffer.begin(),
                            renderer->lastBuffer.end(),
                            [](char c) { return c >= '0' && c <= '7'; });
  }
  // Assert: the script did something.
  EXPECT_TRUE(drewAWall);
  EXPECT_NE(scene->entityAtId(0).transform().position, startPos);
  EXPECT_GT(scene->entityAtId(0).transform().angle, startAngle);
  EXPECT_EQ(shots.shots, 5);
}

TEST_F(Playthrough, PlayerDeathEndsTheSceneWithoutAWinAndFreezesTheEntities) {
  // Arrange
  scene->entityAtId(0).setHealth(0);
  // Act
  engine.update(dt);
  // Assert
  EXPECT_TRUE(scene->sceneOver());
  EXPECT_FALSE(scene->playerWon());
  // Act: later frames, with the player trying to walk away
  std::vector<vec2f> frozen = positions();
  int overwrites = renderer->overwriteCount;
  input->setKeyDown(EntityAction::FORWARD, true);
  for (int f = 0; f < 60; ++f)
    frame();
  // Assert: nothing moves, the scene stays over, the last picture stays.
  EXPECT_EQ(positions(), frozen);
  EXPECT_TRUE(scene->sceneOver());
  EXPECT_FALSE(scene->playerWon());
  EXPECT_EQ(renderer->overwriteCount, overwrites);
}
