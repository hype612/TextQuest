#include "TextQuestCore.h"
#include "Logger.h"
#include <chrono>
#include <ctime>
#include <fstream>
#include <string>
#include <vector>

TextQuestCore::TextQuestCore(GameEngine &ge, std::string textureRoot,
                             std::string seedFile)
    : _ge(ge), _ui(ge.uiMan()), _input(ge.inputHandler()),
      _seedFile(std::move(seedFile)),
      _builder(_input, std::move(textureRoot)), _menus(_ge, _ui, _input) {
  _ge.enableDistanceShading(true);
  std::vector<float> shadingThresholds;
  for (int i = 1; i < 8; i++)
    shadingThresholds.push_back(i * 2);
  _ge.setDistanceShadingThresholds(shadingThresholds);

  _builder.registerEnemyArchetype(
      "ghoul",
      EnemyArchetype{_builder.loadTextureVec("FeralGhoul"), 100, 10.f, 0.2f,
                     0.2f, 180.f, 8.f, 3.f, 3.f, 1.f, 0.8f, 0.3f, 15});
  _builder.registerEnemyArchetype(
      "demon", EnemyArchetype{_builder.loadTextureVec("Cyberdemon"), 500, 25.f,
                              0.35f, 0.35f, 180.f, 12.f, 2.5f, 3.f, 0.7f, 0.5f,
                              0.15f, 50});
}

void TextQuestCore::run() {
  Logger *l = Logger::GetInstance();
  std::optional<unsigned int> savedSeed = loadLastSeed();
  Menus::MenuChoice choice = _menus.showStart(savedSeed);
  if (choice == Menus::MenuChoice::EXIT)
    return;

  std::optional<Difficulty> difficulty = _menus.showDifficulty();
  if (!difficulty)
    return;
  _chosenDifficulty = *difficulty;

  _seed = (choice == Menus::MenuChoice::LAST_SEED && savedSeed)
              ? *savedSeed
              : static_cast<unsigned int>(std::time(nullptr));
  saveSeed(_seed);
  l->log("map seed: " + std::to_string(_seed), LogType::CORE, LogLevel::INFO);

  startScene(_builder.playerMaxHp());
  l->log("all prep is done, now running game..", LogType::CORE, LogLevel::INFO);
  gameLoop();
}

std::optional<unsigned int> TextQuestCore::loadLastSeed() const {
  std::ifstream file(_seedFile);
  unsigned int seed;
  if (file >> seed)
    return seed;
  return std::nullopt;
}

void TextQuestCore::saveSeed(unsigned int seed) const {
  std::ofstream file(_seedFile);
  file << seed << '\n';
  if (!file)
    Logger::GetInstance()->log("could not write " + _seedFile, LogType::CORE,
                               LogLevel::WARNING);
}

void TextQuestCore::startScene(int startHp) {
  _endShown = false;
  _hud.reset();
  _menus.hideEnd();
  _ui.clear();
  SceneBuilder::BuiltScene built =
      _builder.build(_seed + _level, _chosenDifficulty, /*bossCount=*/1);
  built.scene->entityAtId(0).setHealth(startHp);
  _hud = std::make_unique<GameHud>(_ui, _ge.screenSize(), built,
                                   _builder.playerMaxHp(), startHp);
  _ge.setScene(std::move(built.scene));
}

void TextQuestCore::gameLoop() {
  auto previous = std::chrono::steady_clock::now();
  while (true) {
    auto now = std::chrono::steady_clock::now();
    float dt = std::chrono::duration<float>(now - previous).count();

    _ge.update(dt);
    if (_input.rawKeyPressed('x'))
      break;
    if (_input.rawKeyPressed('n'))
      _ge.setDebugOverlay(!_ge.debugOverlay());

    SceneManager &scene = _ge.sceneMan();
    if (!scene.sceneOver()) {
      _hud->update(dt);
    } else {
      // The last enemy and the player can die in the same frame. That counts
      // as a death.
      const int hp = scene.entityAtId(0).health();
      const bool won = scene.playerWon() && hp > 0;
      if (!_endShown) {
        _endShown = true;
        _menus.showEnd(won);
      } else if (won && _input.rawKeyPressed('c')) {
        ++_level;
        startScene(hp);
      } else if (!won && _input.rawKeyPressed('r')) {
        _level = 0;
        startScene(_builder.playerMaxHp());
      }
    }
    _ge.render(dt);
    previous = now;
  }
}
