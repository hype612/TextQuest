// MI-használat: ennek a fájlnak egyes részei Claude Code segítségével készültek vagy módosultak.
// A hallgató felülvizsgálta és átdolgozta; sorszintű elkülönítés nem lehetséges. Lásd: szakdolgozat 3.13.
#ifndef ENTITYMANAGER_H
#define ENTITYMANAGER_H

#include "../Headers/Entity.h"
#include "../Headers/EntityDistance.h"
#include "../Headers/IEntitySceneChannel.h"
#include <deque>
#include <optional>
#include <string>
#include <vector>

class EntityManager {
public:
  EntityManager(IEntitySceneChannel &channel);
  void process(float delta);

  // ================================
  // ways to access items in container
  // ================================

  int entityIdAt(int coordX, int coordY) const;
  int entityCount() const;
  const std::deque<Entity> &entities() const;

  void addEntity(Entity &entity);
  void removeEntity(int id);
  void removeAllEntities();
  Entity &entityAtId(int id);
  std::optional<Entity> extractPlayer();

  // ================================
  // for renderer
  // ================================
  std::string scaledTexOfEntity(int entityId, unsigned int width,
                                unsigned int height, int shadingIdx) const;
  //  returns ascending
  std::vector<EntityDistance>
  entitiesSortedByDistanceTo(const vec2f &target) const;

private:
  void resolveStates();
  void resolveProjectiles();
  void resolveMovement(float delta);
  void resolveVisibility();

  // Dir must always be a unit vector
  std::optional<float> projectileHitDistSq(vec2f origin, vec2f target,
                                           float hit_delta, vec2f dir);
  bool rayBlockedByWall(vec2f origin, vec2f dir, float maxDist) const;

  // deque because it does not reallocate
  // therefore it does not break pointers
  std::deque<Entity> _entityContainer;
  IEntitySceneChannel &_sceneChannel;
};

#endif // ENTITYMANAGER_H
