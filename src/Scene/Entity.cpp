#include "../Headers/Entity.h"
#include "../Headers/IBehaviorController.h"
#include "../Headers/ICollidable.h"
#include "../Headers/Vec2f.h"
#include "Logger.h"
#include "EntityAction.h"
#include <cmath>

// =============
// Constructors
// =============

Entity::Entity(std::unique_ptr<IBehaviorController> behaviourCtrl,
               Transform pos, std::string *tex, int initHP,
               int damage, float collisionRadius, float hitRadius,
               bool isPlayer, float fov_in_deg, float viewDistance)
    : _id(-1), _transform(pos), _texMapper(*tex), _health(initHP),
      _collisionRadius(collisionRadius), _hitRadius(hitRadius),
      _isPlayer(isPlayer), _fov(fov_in_deg * std::numbers::pi_v<float> / 180),
      _viewDistance(viewDistance), _dmg(damage),
      _behaviourCtrl(std::move(behaviourCtrl)) {}

Entity::Entity(std::unique_ptr<IBehaviorController> behaviourCtrl,
               Transform pos, const std::vector<std::string> &texVec,
               int initHP, int damage, float collisionRadius,
               float hitRadius, bool isPlayer, float fov_in_deg,
               float viewDistance)
    : _id(-1), _transform(pos), _texMapper(texVec), _health(initHP),
      _collisionRadius(collisionRadius), _hitRadius(hitRadius),
      _isPlayer(isPlayer), _fov(fov_in_deg * std::numbers::pi_v<float> / 180),
      _viewDistance(viewDistance), _dmg(damage),
      _behaviourCtrl(std::move(behaviourCtrl)) {}
// =============
// Process
// =============
vec2f Entity::process(float delta) {
  if (_lastCollision < _collisionCooldown)
    _lastCollision += delta;
  return _behaviourCtrl->Tick(*this, delta);
}

void Entity::onCollision(ICollidable &other) {
  if (_lastCollision >= _collisionCooldown) {
    _behaviourCtrl->onCollision(*this, other);
    _lastCollision = .0f;
  }
}

void Entity::onVisible(Entity &other) {
  _behaviourCtrl->onVisible(*this, other);
}
void Entity::onHit(Entity &other) { _behaviourCtrl->onHit(*this, other); }
// =============
// Getters
// =============

Collidable Entity::collidableKind() const { return Collidable::ENTITY; }

int Entity::ID() const { return _id; }
bool Entity::isPlayer() const { return _isPlayer; }
float Entity::viewDistance() const { return _viewDistance; }
float Entity::fov() const { return _fov; }
const Transform &Entity::transform() const { return _transform; }
float Entity::collisionCooldown() const { return _collisionCooldown; }
std::string Entity::texture() const { return _texMapper.texture(); }

const std::vector<int> &Entity::texMask() const {
  return _texMapper.mask();
}

std::string Entity::texColumnAt(int height, float hitpoint,
                                   int wallTop) const {
  return texColumnAt(height, hitpoint, wallTop, 0);
}

std::string Entity::texColumnAt(int height, float hitpoint, int wallTop,
                                   int shadingIdx) const {
  return _texMapper.texColumnAt(height, hitpoint, wallTop, shadingIdx);
}

std::vector<int> Entity::maskColumnAt(int height, float hitpoint) {
  return _texMapper.maskColumnAt(height, hitpoint);
}

std::string Entity::scaledTex(unsigned int width, unsigned int height,
                              int shadingIdx) const {
  return _texMapper.scaledTex(width, height, shadingIdx);
}
std::vector<int> Entity::scaledMask(unsigned int width,
                                    unsigned int height) const {
  return _texMapper.scaledMask(width, height);
}
int Entity::health() const { return _health; }
bool Entity::shooting() const { return _isShooting; }
int Entity::dmg() const { return _dmg; }
float Entity::moveSpeedOnDir(EntityAction direction) const {
  return _directionalSpeeds[static_cast<int>(direction)];
}

float Entity::collisionRadius() const { return _collisionRadius; }
float Entity::hitRadius() const { return _hitRadius; }

// =============
// Setters
// =============

void Entity::addToX(float rval_x) { _transform.position.x += rval_x; }

void Entity::addToY(float rval_y) { _transform.position.y += rval_y; }

void Entity::addToAngle(float rval_a) { _transform.angle += rval_a; }

void Entity::addToMoveSpeedOnDirection(float new_speed,
                                       EntityAction direction) {
  if (direction == EntityAction::SHOOT) {
    Logger::GetInstance()->log(
        "addToMoveSpeedOnDirection: called with SHOOT. Ignoring.",
        LogType::SCENE, LogLevel::WARNING);
    return;
  }
  _directionalSpeeds[static_cast<int>(direction)] += new_speed;
}

void Entity::addToMoveSpeedAllDirections(float new_speed) {
  _directionalSpeeds[static_cast<int>(EntityAction::FORWARD)] += new_speed;
  _directionalSpeeds[static_cast<int>(EntityAction::BACKWARD)] += new_speed;
  _directionalSpeeds[static_cast<int>(EntityAction::STRAFE_LEFT)] += new_speed;
  _directionalSpeeds[static_cast<int>(EntityAction::STRAFE_RIGHT)] +=
      new_speed;
}
void Entity::addToTurnSpeedAlldirections(float new_speed) {
  _directionalSpeeds[static_cast<int>(EntityAction::TURN_LEFT)] += new_speed;
  _directionalSpeeds[static_cast<int>(EntityAction::TURN_RIGHT)] += new_speed;
}

void Entity::setMoveSpeedOnDirection(float new_speed, EntityAction direction) {
  if (direction == EntityAction::SHOOT) {
    Logger::GetInstance()->log(
        "setMoveSpeedOnDirection: called with SHOOT. Ignoring.", LogType::SCENE,
        LogLevel::WARNING);
    return;
  }
  _directionalSpeeds[static_cast<int>(direction)] = new_speed;
}

void Entity::setMoveSpeedAllDirectons(float new_speed) {
  _directionalSpeeds[static_cast<int>(EntityAction::FORWARD)] = new_speed;
  _directionalSpeeds[static_cast<int>(EntityAction::BACKWARD)] = new_speed;
  _directionalSpeeds[static_cast<int>(EntityAction::STRAFE_LEFT)] = new_speed;
  _directionalSpeeds[static_cast<int>(EntityAction::STRAFE_RIGHT)] = new_speed;
}
void Entity::setTurnSpeedAlldirections(float new_speed) {
  _directionalSpeeds[static_cast<int>(EntityAction::TURN_LEFT)] = new_speed;
  _directionalSpeeds[static_cast<int>(EntityAction::TURN_RIGHT)] = new_speed;
}

void Entity::move(float delta, EntityAction dir) {
  switch (dir) {
  case EntityAction::FORWARD:
    addToX(sin(_transform.angle) *
           _directionalSpeeds[static_cast<int>(EntityAction::FORWARD)] *
           delta);
    addToY(cos(_transform.angle) *
           _directionalSpeeds[static_cast<int>(EntityAction::FORWARD)] *
           delta);
    break;
  case EntityAction::BACKWARD:
    addToX(-1 * sin(_transform.angle) *
           _directionalSpeeds[static_cast<int>(EntityAction::BACKWARD)] *
           delta);
    addToY(-1 * cos(_transform.angle) *
           _directionalSpeeds[static_cast<int>(EntityAction::BACKWARD)] *
           delta);
    break;
  case EntityAction::STRAFE_LEFT:
    addToX(sin(_transform.angle - (3.14159f / 2.0f)) *
           _directionalSpeeds[static_cast<int>(EntityAction::STRAFE_LEFT)] *
           delta);
    addToY(cos(_transform.angle - (3.14159f / 2.0f)) *
           _directionalSpeeds[static_cast<int>(EntityAction::STRAFE_LEFT)] *
           delta);
    break;
  case EntityAction::STRAFE_RIGHT:
    addToX(sin(_transform.angle + (3.14159f / 2.0f)) *
           _directionalSpeeds[static_cast<int>(EntityAction::STRAFE_RIGHT)] *
           delta);
    addToY(cos(_transform.angle + (3.14159f / 2.0f)) *
           _directionalSpeeds[static_cast<int>(EntityAction::STRAFE_RIGHT)] *
           delta);
    break;
  case EntityAction::TURN_LEFT:
    addToAngle(-1 *
               _directionalSpeeds[static_cast<int>(EntityAction::TURN_LEFT)] *
               delta);
    break;
  case EntityAction::TURN_RIGHT:
    addToAngle(_directionalSpeeds[static_cast<int>(EntityAction::TURN_RIGHT)] *
               delta);
    break;
  case EntityAction::SHOOT:
  case EntityAction::COUNT:
    break; // not a movement, handled by the controller
  }
}

void Entity::setID(int id) {
  if (_id == -1)
    _id = id;
  return;
}

void Entity::clearID() { _id = -1; }

void Entity::setTransform(const Transform &new_transform) {
  _transform = new_transform;
}

void Entity::setShooting(bool new_value) { _isShooting = new_value; }
void Entity::setDmg(int new_value) { _dmg = new_value; }
void Entity::setHealth(int new_value) { _health = new_value; }
