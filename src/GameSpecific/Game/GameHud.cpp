// MI-használat: ennek a fájlnak egyes részei Claude Code segítségével készültek vagy módosultak.
// A hallgató felülvizsgálta és átdolgozta; sorszintű elkülönítés nem lehetséges. Lásd: szakdolgozat 3.13.
#include "GameHud.h"
#include <algorithm>
#include <vector>

GameHud::GameHud(UIManager &ui, vec2i scr, SceneBuilder::BuiltScene &built,
                 int playerMaxHp)
    : GameHud(ui, scr, built, playerMaxHp, playerMaxHp) {}

GameHud::GameHud(UIManager &ui, vec2i scr, SceneBuilder::BuiltScene &built,
                 int playerMaxHp, int currentHp) {
  // Health bar, bottom-left. It gets the room left of the centred viewmodel:
  // 50 wide from 128 columns on, narrower below. The - 2 is the bar's own x = 1
  // plus one empty column, as overlays must not touch.
  const Rect vmArea = ViewmodelPresenter::area(scr.x, scr.y);
  const int hbW = std::clamp(vmArea.x - 2, 12, 50);
  Rect hbArea{1, scr.y - 3, static_cast<unsigned int>(hbW), 3};
  Rect hbWritable{1, 1, hbArea.width - 2, 1};
  UIElementHandle hbHandle = ui.addElement(
      UIElement(hbArea, hbWritable, HealthBarPresenter::design(hbArea)));
  _healthBar = std::make_unique<HealthBarPresenter>(ui, hbHandle, playerMaxHp);
  _healthBar->onHealthChanged(currentHp);

  // Minimap, top-right corner
  const int mmW = 25, mmH = 13;
  Rect mmArea{scr.x - mmW - 1, 1, mmW, mmH};
  Rect mmWritable{1, 1, mmW - 2, mmH - 2};
  UIElementHandle mmHandle = ui.addElement(
      UIElement(mmArea, mmWritable, MinimapPresenter::design(mmArea)));
  _minimap = std::make_unique<MinimapPresenter>(
      ui, mmHandle, *built.scene, built.scene->entityAtId(0).transform());

  // Damage feedback: the player has a single health observer, so fan out to
  // the bar and the flash.
  std::vector<UIElementHandle> flashing{hbHandle, mmHandle};

  // Boss health bar, top centre, on row 4 so that it passes under the engine's
  // debug overlay (rows 1-3). The minimap limits the centred width, as overlays
  // must not overlap or even touch: 26 at 80 columns, 50 from 104 on.
  if (built.enemyCtrl) {
    const int bossW = std::clamp(scr.x - 2 * (mmW + 2), 12, 50);
    Rect bossArea{(scr.x - bossW) / 2, 4, static_cast<unsigned int>(bossW), 3};
    Rect bossWritable{1, 1, bossArea.width - 2, 1};
    UIElementHandle bossHandle = ui.addElement(UIElement(
        bossArea, bossWritable, HealthBarPresenter::design(bossArea)));
    ui.setVisible(bossHandle, false);
    _bossHealth = std::make_unique<BossHealthPresenter>(ui, bossHandle,
                                                        built.enemyMaxHp);
    built.enemyCtrl->setStateObserver(_bossHealth.get());
    built.enemyCtrl->setHealthObserver(_bossHealth.get());
    flashing.push_back(bossHandle);
  }

  _damageFlash =
      std::make_unique<DamageFlashPresenter>(ui, flashing, currentHp);
  _healthFanOut = std::make_unique<HealthObserverFanOut>();
  _healthFanOut->add(_healthBar.get());
  _healthFanOut->add(_damageFlash.get());
  built.playerCtrl->setHealthObserver(_healthFanOut.get());

  // Weapon viewmodel, bottom-centre
  UIElementHandle vmHandle =
      ui.addElement(ViewmodelPresenter::makeElement(vmArea));
  _viewmodel = std::make_unique<ViewmodelPresenter>(ui, vmHandle);
  built.playerCtrl->setShootObserver(_viewmodel.get());
}

void GameHud::update(float dt) {
  _minimap->update();
  _viewmodel->update(dt);
}
