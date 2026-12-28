#include "../Headers/SceneManager.h"
#include "./Camera.h"
#include "./MapManager.h"
#include "EntityManager.h"
#include <cstdlib>
#include <iostream>
#include <numbers>
#include <vector>

SceneManager::SceneManager() : _entityManager(*this), _mapManager() {}
void SceneManager::process(float delta) {
  _entityManager.process(delta);
  if (_winCondition && _winCondition(*this)) {
    _playerWon = true;
    _sceneOver = true;
  }
}

bool SceneManager::sceneOver() const { return _sceneOver; }
bool SceneManager::playerWon() const { return _playerWon; }

void SceneManager::setWinCondition(
    std::function<bool(const SceneManager &)> win_cond) {
  _winCondition = win_cond;
}

// Map Related functions
void SceneManager::initializeNewMap(std::string &map, int mapWidth,
                                    int mapHeight) {
  _mapManager.uploadNewMap(map, mapWidth, mapHeight);
}

int SceneManager::mapHeight() const { return _mapManager.mapHeight(); }
int SceneManager::mapWidth() const { return _mapManager.mapWidth(); }

bool SceneManager::isMapAvailable() const {
  return _mapManager.isMapAvailable();
}

void SceneManager::uploadTextureForWall(const char &mapChar,
                                        std::string &wallTex) {
  _mapManager.uploadWallTextureFor(mapChar, wallTex);
}

void SceneManager::uploadTextureVecForWall(const char &mapChar,
                                           std::vector<std::string> &wallTexV) {
  _mapManager.uploadWallTextureVecFor(mapChar, wallTexV);
}

bool SceneManager::canMoveTo(const vec2f &dest, float radius) const {
  // test the corners of the bounding box so the entity doesn't overlap walls
  for (float dx : {-radius, radius}) {
    for (float dy : {-radius, radius}) {
      int x = static_cast<int>(std::floor(dest.x + dx));
      int y = static_cast<int>(std::floor(dest.y + dy));
      if (_mapManager.isOutOfBounds(x, y) || _mapManager.isWall(x, y))
        return false;
    }
  }
  return true;
}

void SceneManager::playerDiedNotify() { _sceneOver = true; }

bool SceneManager::isOutOfBounds(int test_x, int test_y) const {
  return _mapManager.isOutOfBounds(test_x, test_y);
}
bool SceneManager::isWall(int test_x, int test_y) const {
  return _mapManager.isWall(test_x, test_y);
}

// Entity Related functions
Entity &SceneManager::entityAtId(int id) {
  return _entityManager.entityAtId(id);
}
void SceneManager::AddEntity(Entity &entity) {
  _entityManager.addEntity(entity);
}
void SceneManager::removeEntity(Entity &entity) {
  _entityManager.removeEntity(entity.ID());
}
void SceneManager::removeEntity(int entityId) {
  _entityManager.removeEntity(entityId);
}
void SceneManager::removeAllEntities() { _entityManager.removeAllEntities(); }
std::optional<Entity> SceneManager::extractPlayer() {
  return _entityManager.extractPlayer();
}

std::vector<EntityDistance>
SceneManager::entitiesSortedByDistanceTo(const vec2f &target) const {
  return _entityManager.entitiesSortedByDistanceTo(target);
}

const std::deque<Entity> &SceneManager::entities() const {
  return _entityManager.entities();
}

// Camera
const Camera &SceneManager::camera() const {
  if (!_camera.has_value()) {
    Logger::GetInstance()->log(
        "Camera accessed before SetCameraFollow was ever called", LogType::CORE,
        LogLevel::ERROR);
    throw(std::logic_error(
        "Camera accessed before SetCameraFollow was ever called"));
  }
  return *_camera;
}

const Camera *SceneManager::cameraPtr() const {
  return _camera.has_value() ? &(*_camera) : nullptr;
}

const Transform &SceneManager::cameraFollow() const {
  if (!_camera.has_value()) {
    Logger::GetInstance()->log(
        "Camera accessed before SetCameraFollow was ever called", LogType::CORE,
        LogLevel::ERROR);
    throw(std::logic_error(
        "Camera accessed before SetCameraFollow was ever called"));
  }
  return _camera->follow();
}

void SceneManager::setCameraFollow(const Transform &new_follow) {
  if (!_camera.has_value())
    _camera.emplace(new_follow, std::numbers::pi_v<float> / 2.f); // 90 deg
  else
    _camera->setFollow(new_follow);
}

void SceneManager::setCameraFovDegrees(float newfov) {
  _camera->setFovDegrees(newfov);
}
