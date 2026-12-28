// MI-használat: ennek a fájlnak egyes részei Claude Code segítségével készültek vagy módosultak.
// A hallgató felülvizsgálta és átdolgozta; sorszintű elkülönítés nem lehetséges. Lásd: szakdolgozat 3.13.
#ifndef GAMEHUD_H
#define GAMEHUD_H

#include "../Headers/BossHealthPresenter.h"
#include "../Headers/DamageFlashPresenter.h"
#include "../Headers/HealthBarPresenter.h"
#include "../Headers/HealthObserverFanOut.h"
#include "../Headers/MinimapPresenter.h"
#include "../Headers/ViewmodelPresenter.h"
#include "SceneBuilder.h"
#include "UIManager.h"
#include <memory>

class GameHud {
public:
  GameHud(UIManager &ui, vec2i screen, SceneBuilder::BuiltScene &built,
          int playerMaxHp);
  // For a player who does not start at full health.
  GameHud(UIManager &ui, vec2i screen, SceneBuilder::BuiltScene &built,
          int playerMaxHp, int currentHp);

  // Per-frame refresh of the parts that are not event-driven.
  void update(float dt);

  GameHud(const GameHud &) = delete;
  GameHud &operator=(const GameHud &) = delete;
  GameHud(GameHud &&) = delete;
  GameHud &operator=(GameHud &&) = delete;

private:
  std::unique_ptr<HealthBarPresenter> _healthBar;
  std::unique_ptr<BossHealthPresenter> _bossHealth;
  std::unique_ptr<MinimapPresenter> _minimap;
  std::unique_ptr<DamageFlashPresenter> _damageFlash;
  std::unique_ptr<ViewmodelPresenter> _viewmodel;
  std::unique_ptr<HealthObserverFanOut> _healthFanOut;
};

#endif // GAMEHUD_H
