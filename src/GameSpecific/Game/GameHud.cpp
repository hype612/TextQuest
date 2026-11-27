#include "GameHud.h"
#include <algorithm>
#include <vector>

GameHud::GameHud(UIManager &ui, vec2i scr, SceneBuilder::BuiltScene &built,
                 int playerMaxHp) {
  // Health bar
  Rect hbArea{1, scr.y - 3, 50, 3};
  Rect hbWritable{1, 1, 48, 1};
  UIElementHandle hbHandle = ui.addElement(
      UIElement(hbArea, hbWritable, HealthBarPresenter::design(hbArea)));
  _healthBar = std::make_unique<HealthBarPresenter>(ui, hbHandle, playerMaxHp);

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

  // Boss health bar, top centre, between the engine's debug overlay (36 wide at
  // x = 1) and the minimap. Overlays must not overlap or even touch, and the
  // debug overlay is the nearer neighbour, so it limits the centred width: 50
  // from 126 columns on, shrinking to 12 at 88.
  if (built.enemyCtrl) {
    const int debugRight = 1 + 36;
    const int bossW = std::clamp(scr.x - 2 * (debugRight + 1), 12, 50);
    Rect bossArea{(scr.x - bossW) / 2, 1, static_cast<unsigned int>(bossW), 3};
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
      std::make_unique<DamageFlashPresenter>(ui, flashing, playerMaxHp);
  _healthFanOut = std::make_unique<HealthObserverFanOut>();
  _healthFanOut->add(_healthBar.get());
  _healthFanOut->add(_damageFlash.get());
  built.playerCtrl->setHealthObserver(_healthFanOut.get());

  // Weapon viewmodel, bottom-centre
  UIElementHandle vmHandle = ui.addElement(
      ViewmodelPresenter::makeElement(ViewmodelPresenter::area(scr.x, scr.y)));
  _viewmodel = std::make_unique<ViewmodelPresenter>(ui, vmHandle);
  built.playerCtrl->setShootObserver(_viewmodel.get());
}

void GameHud::update(float dt) {
  _minimap->update();
  _viewmodel->update(dt);
}
