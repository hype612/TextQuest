#ifndef TEXTQUESTCORE_H
#define TEXTQUESTCORE_H

#include "Core.h"
#include "Difficulty.h"
#include "GameHud.h"
#include "IInputHandler.h"
#include "Menus.h"
#include "SceneBuilder.h"
#include "UIManager.h"
#include <memory>
#include <optional>
#include <string>

class TextQuestCore {
public:
  // `textureRoot` holds one directory per texture (FeralGhoul, Cyberdemon,
  // ...), `seedFile` stores the seed of the last map. Both are relative to the
  // working directory, so run from the repo root.
  explicit TextQuestCore(GameEngine &ge,
                         std::string textureRoot = "Resources/Textures/",
                         std::string seedFile = "last_seed.txt");
  void run();

  TextQuestCore(const TextQuestCore &) = delete;
  TextQuestCore &operator=(const TextQuestCore &) = delete;
  TextQuestCore(TextQuestCore &&) = delete;
  TextQuestCore &operator=(TextQuestCore &&) = delete;

private:
  std::optional<unsigned int> loadLastSeed() const;
  void saveSeed(unsigned int seed) const;

  // Builds and starts the current level, with the player at `startHp`.
  void startScene(int startHp);
  // The frame loop. Runs until the player quits with x.
  void gameLoop();

  // Seed of the run. Level n (0-based) is built from _seed + n, so restarting
  // or replaying the seed gives the same sequence of maps.
  unsigned int _seed = 0;
  unsigned int _level = 0;

  // True once the end screen has been shown for the current scene.
  bool _endShown = false;

  Difficulty _chosenDifficulty = NORMAL;
  GameEngine &_ge;
  UIManager &_ui;
  IInputHandler &_input;
  const std::string _seedFile;
  SceneBuilder _builder;
  Menus _menus;
  // Per-scene. Declared last so it is destroyed first: its presenters observe
  // the scene's controllers and use _ui.
  std::unique_ptr<GameHud> _hud;
};

#endif // TEXTQUESTCORE_H
