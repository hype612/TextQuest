#include "../Headers/DamageFlashPresenter.h"
#include "../../Headers/UIElement.h"

namespace {
constexpr uint32_t flash_red = 0xFF3030;
constexpr float flash_seconds = 0.25f;
} // namespace

DamageFlashPresenter::DamageFlashPresenter(UIManager &ui,
                                           std::vector<UIElementHandle> handles,
                                           int startHealth)
    : _ui(ui), _handles(std::move(handles)), _last(startHealth) {}

void DamageFlashPresenter::onHealthChanged(int current) {
  bool damaged = current < _last;
  _last = current;
  if (!damaged)
    return;
  for (UIElementHandle h : _handles)
    if (UIElement *el = _ui.elementAt(h))
      el->setColorForSec(flash_red, std::nullopt, flash_seconds);
}
