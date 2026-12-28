#include "../Headers/BossHealthPresenter.h"

BossHealthPresenter::BossHealthPresenter(UIManager &ui, UIElementHandle handle,
                                         int maxHealth)
    : _ui(ui), _handle(handle), _bar(ui, handle, maxHealth) {}

void BossHealthPresenter::onHealthChanged(int current) {
  _bar.onHealthChanged(current);
  _dead = current <= 0;
  _ui.setVisible(_handle, !_dead);
}

void BossHealthPresenter::onStateChanged(const std::string &state) {
  if (!_dead && state != "IDLE")
    _ui.setVisible(_handle, true);
}
