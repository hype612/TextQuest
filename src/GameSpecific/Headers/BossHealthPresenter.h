#ifndef BOSSHEALTHPRESENTER_H
#define BOSSHEALTHPRESENTER_H

#include "HealthBarPresenter.h"
#include "IEnemyStateObserver.h"
#include "IHealthObserver.h"
#include "UIManager.h"
#include <string>

// Health bar of the boss. The element should start hidden: it is revealed when
// the boss notices the player or takes damage, and hidden for good once it dies.
class BossHealthPresenter : public IHealthObserver, public IEnemyStateObserver {
public:
  BossHealthPresenter(UIManager &ui, UIElementHandle handle, int maxHealth);

  void onHealthChanged(int current) override;
  void onStateChanged(const std::string &state) override;

private:
  UIManager &_ui;
  UIElementHandle _handle;
  HealthBarPresenter _bar;
  bool _dead = false;
};

#endif // BOSSHEALTHPRESENTER_H
