#ifndef ENTITY_H
#define ENTITY_H

#include <array>
#include <memory>
#include <string>
#include <vector>

#include "IBehaviorController.h"
#include "ICollidable.h"
#include "EntityAction.h"
#include "TextureMapper.h"
#include "Transform.h"
#include "Vec2f.h"

class Entity : public ICollidable {
public:
  // =============
  // Constructors
  // =============
  Entity(std::unique_ptr<IBehaviorController> behaviourCtrl, Transform pos,
         std::string *tex, int initHP, int maxHP, int damage,
         float collisionRadius, float hitRadius, bool isPlayer, float fov_in_deg, float viewDistance);
  Entity(std::unique_ptr<IBehaviorController> behaviourCtrl, Transform pos,
         const std::vector<std::string> &texVec, int initHP, int maxHP,
         int damage, float collisionRadius, float hitRadius, bool isPlayer,
         float fov_in_deg, float viewDistance);
  Entity() = delete;

  // =============
  // Process
  // =============

  vec2f process(float delta);
  void onCollision(ICollidable &other);
  void onVisible(Entity &other);
  void onHit(Entity &other);
  // =============
  // Getters
  // =============

  Collidable collidableKind() const override;
  int ID() const;
  bool isPlayer() const;
  float viewDistance() const;
  float fov() const;
  const Transform &transform() const;
  float collisionCooldown() const;

  std::string texture() const;
  // One texture column scaled to `height` rows; only the rows
  // [visibleTop, visibleBot) are returned. Same as TextureMapper::texColumnAt.
  std::string texColumnAt(int height, float hitpoint, int visibleTop,
                          int visibleBot) const;
  std::string texColumnAt(int height, float hitpoint, int visibleTop,
                          int visibleBot, int shadingIdx) const;
  std::string scaledTex(unsigned int width, unsigned int height,
                        int shadingIdx) const;

  int health() const;
  // upper bound for healing; setHealth does not clamp to it
  int maxHealth() const;
  bool shooting() const;
  int dmg() const;
  float moveSpeedOnDir(EntityAction direction) const;
  // movement: walls and entity-vs-entity spacing
  float collisionRadius() const;
  // hitscan: how big the entity is as a projectile target
  float hitRadius() const;

  // =============
  // Setters
  // =============

  void setID(int id);
  // makes the entity adoptable by another EntityManager
  void clearID();
  void setHealth(int new_value);
  void setTransform(const Transform &new_transform);
  void setShooting(bool new_value);
  void setDmg(int new_value);

  void addToX(float rval_x);
  void addToY(float rval_y);
  void addToAngle(float rval_a);
  void addToMoveSpeedOnDirection(float new_speed, EntityAction direction);
  void addToMoveSpeedAllDirections(float new_speed);
  void addToTurnSpeedAlldirections(float new_speed);

  void setMoveSpeedOnDirection(float new_speed, EntityAction direction);
  void setMoveSpeedAllDirectons(float new_speed);
  void setTurnSpeedAlldirections(float new_speed);

private:
  int _id;
  Transform _transform;
  TextureMapper _texMapper;
  int _health;
  int _maxHealth;
  float _collisionRadius;
  float _hitRadius;
  bool _isPlayer;
  float _fov;
  float _viewDistance;
  float _collisionCooldown = .2f;
  float _lastCollision = .0f;
  bool _isShooting = false;
  int _dmg;
  std::unique_ptr<IBehaviorController> _behaviourCtrl;
  std::array<float, entityActionCount> _directionalSpeeds{};
};

#endif // ENTITY_H
