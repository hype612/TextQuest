// MI-használat: ennek a fájlnak egyes részei Claude Code segítségével készültek vagy módosultak.
// A hallgató felülvizsgálta és átdolgozta; sorszintű elkülönítés nem lehetséges. Lásd: szakdolgozat 3.13.
#include "../Headers/EnemyBehaviorController.h"
#include "../Headers/Entity.h"
#include "../Headers/PlayerBehaviorController.h"
#include "EntityAction.h"
#include "ICollidable.h"
#include "Vec2f.h"
#include <cmath>
#include <cstdlib>
#include <numbers>
#include <utility>

EnemyBehaviorController::EnemyBehaviorController(
    std::vector<vec2f> patrol_points, float shootCooldown, float shootDistance,
    float reactionDelay, float missChance)
    : _state(State::IDLE), _patrolPoints(std::move(patrol_points)),
      _targetE(nullptr), _shootCooldown(shootCooldown),
      _maxShootDist(shootDistance), _reactionDelay(reactionDelay),
      _missChance(missChance) {}

vec2f EnemyBehaviorController::Tick(Entity &self, float delta) {
  self.setShooting(false);
  // Dead enemies stay in the container, so they still get ticked.
  if (self.health() <= 0)
    return self.transform().position;
  _lastShot += delta;
  State prevState = _state;
  updateState(self);
  if (_state != prevState) {
    // First sighting: restart the shot timer so the first shot comes after
    // the reaction delay (with some jitter), not instantly.
    if (prevState == State::IDLE) {
      float jitter = 1.f + (rand() % 50) / 100.f;
      _lastShot = _shootCooldown - _reactionDelay * jitter;
    }
    if (_stateObserver)
      _stateObserver->onStateChanged(stateName(_state));
  }
  vec2f ret = self.transform().position;
  switch (_state) {
  case State::IDLE:
    patrol(self, ret, delta);
    break;
  case State::CHASE:
    chase(self, ret, delta);
    break;
  case State::ATTACK:
    attack(self, delta);
    break;
  }
  return ret;
}

void EnemyBehaviorController::patrol(Entity &self, vec2f &acc_intent,
                                     float delta) {
  if (_patrolPoints.size() < 2)
    return;

  // Waiting after bumping into another entity: stand still.
  if (_collisionWait > 0.f) {
    _collisionWait -= delta;
    return;
  }

  vec2f rel = _patrolPoints[_patrolIdx] - self.transform().position;
  if (rel.x * rel.x + rel.y * rel.y <= _patrolArriveDistSq) {
    int next = _patrolIdx + _patrolDir;
    if (next < 0 || next >= static_cast<int>(_patrolPoints.size())) {
      _patrolDir = -_patrolDir;
      next = _patrolIdx + _patrolDir;
    }
    _patrolIdx = next;
    return;
  }

  float angle_diff = std::atan2(rel.x, rel.y) - self.transform().angle;
  angle_diff = std::atan2(std::sin(angle_diff), std::cos(angle_diff));
  const float angle_epsilon = 0.05f;
  if (angle_diff > angle_epsilon)
    acc_intent += moveIntent(EntityAction::TURN_RIGHT, self, delta);
  else if (angle_diff < -angle_epsilon)
    acc_intent += moveIntent(EntityAction::TURN_LEFT, self, delta);

  if (std::abs(angle_diff) < _patrolFaceTolerance)
    acc_intent += moveIntent(EntityAction::FORWARD, self, delta);
}
void EnemyBehaviorController::chase(Entity &self, vec2f &acc_intent,
                                    float delta) {
  vec2f target = _targetE->transform().position;
  vec2f rel = target - self.transform().position;
  float dist_to_target_sq = rel.x * rel.x + rel.y * rel.y;

  float angle_diff = std::atan2(rel.x, rel.y) - self.transform().angle;
  angle_diff = std::atan2(std::sin(angle_diff), std::cos(angle_diff));
  float angle_epsilon = 0.05f;
  if (angle_diff > angle_epsilon) {
    acc_intent += moveIntent(EntityAction::TURN_RIGHT, self, delta);
  }

  if (angle_diff < -angle_epsilon) {
    acc_intent += moveIntent(EntityAction::TURN_LEFT, self, delta);
  }

  if (dist_to_target_sq > _maxShootDist * _maxShootDist)
    acc_intent += moveIntent(EntityAction::FORWARD, self, delta);
}

void EnemyBehaviorController::attack(Entity &self, float delta) {
  vec2f target = _targetE->transform().position;
  vec2f rel = target - self.transform().position;

  float angle_diff = std::atan2(rel.x, rel.y) - self.transform().angle;
  angle_diff = std::atan2(std::sin(angle_diff), std::cos(angle_diff));
  const float angle_epsilon = 0.05f;

  if (angle_diff > angle_epsilon) {
    moveIntent(EntityAction::TURN_RIGHT, self, delta);
  } else if (angle_diff < -angle_epsilon) {
    moveIntent(EntityAction::TURN_LEFT, self, delta);
  } else {
    shoot(self);
  }
}

void EnemyBehaviorController::shoot(Entity &self) {
  if (_lastShot < _shootCooldown) {
    return;
  }
  bool shootstate = (rand() % 10000) / 10000.0f >= _missChance;
  self.setShooting(shootstate);
  _lastShot = 0.f;
}

// Only change the state
// do not introduce side effects
void EnemyBehaviorController::updateState(Entity &self) {
  if (_targetE == nullptr) {
    return;
  }

  vec2f target = _targetE->transform().position;
  float dist_to_target_sq = (target.x - self.transform().position.x) *
                                (target.x - self.transform().position.x) +
                            (target.y - self.transform().position.y) *
                                (target.y - self.transform().position.y);

  if (_state == State::IDLE) {
    if (dist_to_target_sq > _maxShootDist * _maxShootDist) {
      _state = State::CHASE;
      return;
    } else {
      _state = State::ATTACK;
    }
  } else if (_state == State::CHASE) {
    if (dist_to_target_sq <= _maxShootDist * _maxShootDist) {
      _state = State::ATTACK;
    }
  } else if (_state == State::ATTACK) {

    if (dist_to_target_sq > _maxShootDist * _maxShootDist) {
      _state = State::CHASE;
    }
  }
}

vec2f EnemyBehaviorController::moveIntent(EntityAction dir, Entity &self,
                                          float delta) {
  switch (dir) {
  case EntityAction::FORWARD:
    return {sinf(self.transform().angle) * self.moveSpeedOnDir(dir) * delta,
            cosf(self.transform().angle) * self.moveSpeedOnDir(dir) * delta};
    break;
  case EntityAction::BACKWARD:
    return {
        -1 * sinf(self.transform().angle) * self.moveSpeedOnDir(dir) * delta,
        -1 * cosf(self.transform().angle) * self.moveSpeedOnDir(dir) * delta};
    break;
  case EntityAction::STRAFE_LEFT:
    return {sinf(self.transform().angle - (std::numbers::pi_v<float> / 2.f)) *
                self.moveSpeedOnDir(dir) * delta,
            cosf(self.transform().angle - (std::numbers::pi_v<float> / 2.f)) *
                self.moveSpeedOnDir(dir) * delta};

    break;
  case EntityAction::STRAFE_RIGHT:
    return {
        std::sin(self.transform().angle + (std::numbers::pi_v<float> / 2.f)) *
            self.moveSpeedOnDir(dir) * delta,
        std::cos(self.transform().angle + (std::numbers::pi_v<float> / 2.f)) *
            self.moveSpeedOnDir(dir) * delta};

    break;
  case EntityAction::TURN_LEFT:
    self.addToAngle(-1 * self.moveSpeedOnDir(dir) * delta);
    return {0.f, 0.f};
    break;
  case EntityAction::TURN_RIGHT:
    self.addToAngle(self.moveSpeedOnDir(dir) * delta);
    return {0.f, 0.f};
    break;
  case EntityAction::SHOOT: // handled in shoot()
  case EntityAction::COUNT:
    break;
  }
  return {0.f, 0.f};
}

std::string EnemyBehaviorController::stateName(State s) const {
  switch (s) {
  case State::IDLE:
    return "IDLE";
  case State::CHASE:
    return "CHASE";
  case State::ATTACK:
    return "ATTACK";
  }
  return "UNKNOWN";
}

void EnemyBehaviorController::onCollision(Entity &, ICollidable &other) {
  // Two patrolling enemies walking towards each other would push against each
  // other forever. Each one waits a random moment (so they do not wake up in
  // sync) and then walks back towards the previous patrol point.
  if (other.collidableKind() != Collidable::ENTITY || _state != State::IDLE ||
      _patrolPoints.size() < 2 || _collisionWait > 0.f)
    return;
  _collisionWait = 0.3f + (rand() % 71) / 100.f; // 0.3 .. 1.0 s
  const int prev = _patrolIdx - _patrolDir;
  _patrolDir = -_patrolDir;
  if (prev >= 0 && prev < static_cast<int>(_patrolPoints.size()))
    _patrolIdx = prev;
}
void EnemyBehaviorController::onVisible(Entity &, Entity &other) {
  // register player as target
  if (!other.isPlayer() || _targetE != nullptr) {
    return;
  }
  _targetE = &other;
}

void EnemyBehaviorController::onHit(Entity &self, Entity &other) {
  const bool wasAlive = self.health() > 0;
  self.setHealth(self.health() - other.dmg());
  if (_healthObserver)
    _healthObserver->onHealthChanged(self.health());
  // Only the killing hit heals, and enemies can also shoot each other.
  if (wasAlive && self.health() <= 0 && other.isPlayer() && _healTarget)
    _healTarget->heal(other, _healAmount);
}
