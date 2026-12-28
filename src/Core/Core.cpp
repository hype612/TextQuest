// MI-használat: ennek a fájlnak egyes részei Claude Code segítségével készültek vagy módosultak.
// A hallgató felülvizsgálta és átdolgozta; sorszintű elkülönítés nem lehetséges. Lásd: szakdolgozat 3.13.
#include "../Headers/Core.h"
#include "../Headers/Camera.h"
#include "../Headers/EntityDistance.h"
#include "../Headers/Logger.h"
#include "../Headers/Transform.h"
#include "SceneManager.h"
#include "UIManager.h"
#include "Vec2f.h"
#include "Vec2i.h"
#include "WallSide.h"
#include <algorithm>
#include <cmath>
#include <memory>
#include <stdexcept>
#include <string>

GameEngine::GameEngine(std::unique_ptr<IRenderer> renderer,
                       std::unique_ptr<IInputHandler> inputhandler)
    : _renderer(std::move(renderer)), _inputHandler(std::move(inputhandler)) {
  if (!_renderer) {
    Logger::GetInstance()->log(
        "GameEngine: renderer passed for ctor is nullptr", LogType::CORE,
        LogLevel::ERROR);
    throw(std::invalid_argument(
        "GameEngine: renderer passed for ctor is nullptr"));
  }
  if (!_inputHandler) {
    Logger::GetInstance()->log(
        "GameEngine: inputhandler passed for ctor is nullptr", LogType::CORE,
        LogLevel::ERROR);
    throw(std::invalid_argument(
        "GameEngine: inputhandler passed for ctor is nullptr"));
  }
  _uimanager = std::make_unique<UIManager>(*_renderer);
  screen = std::make_unique<char[]>(_renderer->screenWidth() *
                                    _renderer->screenHeight());
  _zBuffer.reserve(_renderer->screenWidth());
}

void GameEngine::enableDistanceShading(bool enabled) {
  _shadingEnabled = enabled;
  if (_renderAssetManager)
    _renderAssetManager->setDistanceShading(enabled);
}
void GameEngine::setDistanceShadingThresholds(
    const std::vector<float> &thresholds) {
  _shadingThresholds = thresholds;
  if (_renderAssetManager)
    _renderAssetManager->setDistanceShadingThresholds(thresholds);
}

vec2i GameEngine::screenSize() { return _renderer->screenSize(); }

SceneManager &GameEngine::sceneMan()
{
  if (!_sceneManager)
  {
    Logger::GetInstance()->log("GameEngine::sceneMan: called before adding a scene.", LogType::CORE, LogLevel::ERROR);
    throw(std::logic_error("GameEngine::sceneMan: called before adding a scene."));
  }
  return *_sceneManager;
}
IInputHandler &GameEngine::inputHandler() { return *_inputHandler; }
UIManager &GameEngine::uiMan() { return *_uimanager; }

void GameEngine::setScene(std::unique_ptr<SceneManager> sc_man)
{
  _pendingScene = std::move(sc_man);
}
void GameEngine::applyPendingScene()
{
  if (!_pendingScene)
    return;
  if (!_pendingScene->cameraPtr())
  {
    Logger::GetInstance()->log("No camera was set for the pending scene",
                               LogType::CORE, LogLevel::ERROR);
    throw(std::runtime_error("No camera was set for the pending scene"));
  }
  if (!_pendingScene->isMapAvailable())
  {
    Logger::GetInstance()->log("No map was uploaded for the pending scene",
                               LogType::CORE, LogLevel::ERROR);
    throw(std::runtime_error("No map was uploaded for the pending scene"));
  }
  _sceneManager = std::move(_pendingScene);
  _renderAssetManager.emplace(*_sceneManager);
  _renderAssetManager->setDistanceShading(_shadingEnabled);
  _renderAssetManager->setDistanceShadingThresholds(_shadingThresholds);
  _inputHandler->resetInputState();
  createDebugOverlay();
}

void GameEngine::createDebugOverlay()
{
  _uimanager->removeElement(_debugHandle);
  if (!_debugEnabled)
    return;
  const Rect area{1, 1, 36, 2};
  _debugHandle = _uimanager->addElement(
      UIElement(area, Rect{0, 0, area.width, area.height}, {}, true));
}

void GameEngine::setDebugOverlay(bool enabled)
{
  if (enabled == _debugEnabled)
    return;
  _debugEnabled = enabled;
  // Without an active scene, applyPendingScene creates it later.
  if (_sceneManager)
    createDebugOverlay();
}

void GameEngine::updateDebugOverlay(const Camera *cam, float dt)
{
  UIElement *dbg = _uimanager->elementAt(_debugHandle);
  if (!dbg)
    return;
  dbg->updateContent({"C.x: " + std::to_string(cam->follow().position.x) +
                          " C.y: " + std::to_string(cam->follow().position.y),
                      "angle: " + std::to_string(cam->follow().angle) +
                          " fps: " + std::to_string(1.f / dt)});
}

void GameEngine::update(float dt) {
  applyPendingScene();
  _inputHandler->ReceiveInput();
  if (_sceneManager && !_sceneManager->sceneOver())
    _sceneManager->process(dt);
}

void GameEngine::render(float dt) {
  if (_sceneManager) {
    const Camera *cam = _sceneManager->cameraPtr();
    if (!_sceneManager->sceneOver()) {
      _zBuffer.clear();
      RayCastingProcess(cam);
      EntityProjectionProcess(cam);
      _renderer->OverwriteBuffer(screen.get());
    }
    updateDebugOverlay(cam, dt);
  }
  // UI must update overlay planes before PrintBuffer renders them, else HUD lags a frame.
  _uimanager->process(dt);
  _renderer->PrintBuffer();
}

void GameEngine::RayCastingProcess(const Camera *cam) {
  const float max_raylength = 50.f;
  int screenHeight = _renderer->screenHeight();
  int screenWidth = _renderer->screenWidth();
  vec2f playerDir{std::sin(cam->follow().angle), std::cos(cam->follow().angle)};
  vec2f planeV{std::cos(cam->follow().angle) * std::tan(cam->fov() / 2.f),
               -std::sin(cam->follow().angle) * std::tan(cam->fov() / 2.f)};
  for (int x = 0; x < screenWidth; x++) {
    bool hitwall = false; // init for DDA
    WallSide side = WallSide::NOHIT;
    float rayLength = 0;
    float cameraX = 2.f * x / (float)screenWidth - 1.f;
    vec2f rayDir{playerDir + planeV * cameraX};
    vec2f deltaDist{(rayDir.x == 0.f) ? 1e30f : std::abs(1.f / rayDir.x),
                    (rayDir.y == 0.f) ? 1e30f : std::abs(1.f / rayDir.y)};
    vec2i stepDir{(rayDir.x >= 0.f) ? 1 : -1, (rayDir.y >= 0.f) ? 1 : -1};
    vec2i mapPos{static_cast<int>(cam->follow().position.x),
                 static_cast<int>(cam->follow().position.y)};
    vec2f sideDist{(stepDir.x == 1) ? mapPos.x + 1.f - cam->follow().position.x
                                    : cam->follow().position.x - mapPos.x,
                   (stepDir.y == 1) ? mapPos.y + 1.f - cam->follow().position.y
                                    : cam->follow().position.y - mapPos.y};
    sideDist.x = sideDist.x * deltaDist.x;
    sideDist.y = sideDist.y * deltaDist.y;
    while (!hitwall) {
      // rayLength == length when ray enters new cell
      if (sideDist.x < sideDist.y) {
        rayLength = sideDist.x;
        sideDist.x += deltaDist.x;
        mapPos.x += stepDir.x;
        side = WallSide::HORIZONTAL;
      } else {
        rayLength = sideDist.y;
        sideDist.y += deltaDist.y;
        mapPos.y += stepDir.y;
        side = WallSide::VERTICAL;
      }
      if (rayLength >= max_raylength)
        break;
      if (_sceneManager->isOutOfBounds(mapPos.x, mapPos.y)) {
        sideDist.x = max_raylength;
        sideDist.y = max_raylength;
        break;
      }
      if (_sceneManager->isWall(mapPos.x, mapPos.y)) {
        hitwall = true;
      }
    }
    float distance_to_wall = (side == WallSide::HORIZONTAL)
                                 ? sideDist.x - deltaDist.x
                                 : sideDist.y - deltaDist.y;
    float hitpoint =
        (side == WallSide::HORIZONTAL)
            ? cam->follow().position.y + distance_to_wall * rayDir.y
            : cam->follow().position.x + distance_to_wall * rayDir.x;
    hitpoint -= std::floorf(hitpoint);
    if (distance_to_wall < 0.0001f)
      distance_to_wall = 0.0001f;
    int wallHeight = static_cast<int>(screenHeight / distance_to_wall);
    int ceiling = (screenHeight / 2) - (wallHeight / 2);
    int floor = ceiling + wallHeight - 1; // inclusive: wallHeight rows
    ceiling = std::max(0, ceiling);
    floor = std::min(screenHeight - 1, floor);
    std::string toRender = std::string();
    if (!hitwall) {
      side = WallSide::NOHIT;
      distance_to_wall = max_raylength;
      hitpoint = 0.f;
      ceiling = screenHeight / 2;
      floor = screenHeight / 2;
    } else {
      int wallTop = (screenHeight / 2) - (wallHeight / 2);
      int visibleTop = std::max(0, -wallTop);
      int visibleBot = std::min(screenHeight - wallTop, (int)wallHeight);
      toRender = _renderAssetManager->charColumn(
          {mapPos.x, mapPos.y, wallHeight, visibleTop, visibleBot, hitpoint,
           distance_to_wall});
    }
    _zBuffer.push_back(distance_to_wall);
    RenderCol(ceiling, floor, x, screenWidth, screenHeight, toRender);
  }
}
void GameEngine::RenderCol(int ceiling, int floor, int col, int screenWidth,
                           int screenHeight, const std::string &toRender) {
  wchar_t floorShade;
  int x = col;
  int toRenderIt = 0;
  int colHeight =
      std::min(toRender.size(), static_cast<size_t>(floor - ceiling + 1));
  for (int y = 0; y < screenHeight; y++) {
    if (y < ceiling) {
      screen[y * screenWidth + x] = ' ';
    } else if (y >= ceiling && y <= floor) {
      if (toRenderIt < colHeight) {
        screen[y * screenWidth + x] = toRender[toRenderIt];
        toRenderIt++;
      } else {
        screen[y * screenWidth + x] = ' ';
      }
    } else {
      float b =
          1 - (((float)y - screenHeight / 2.0f) / ((float)screenHeight / 2.0f));
      if (b < 0.25)
        floorShade = '#';
      else if (b < 0.5)
        floorShade = 'x';
      else if (b < 0.75)
        floorShade = '.';
      else if (b < 0.9)
        floorShade = '-';
      else
        floorShade = ' ';
      screen[y * screenWidth + x] = floorShade;
    }
  }
}
void GameEngine::EntityProjectionProcess(const Camera *cam) {
  std::vector<EntityDistance> entities =
      _sceneManager->entitiesSortedByDistanceTo(cam->follow().position);
  vec2f camDir{std::sin(cam->follow().angle), std::cos(cam->follow().angle)};
  vec2f planeV{std::cos(cam->follow().angle) * std::tan(cam->fov() / 2.f),
               -std::sin(cam->follow().angle) * std::tan(cam->fov() / 2.f)};
  vec2f ic1{camDir.y, -planeV.y}, ic2{-camDir.x, planeV.x};
  float ideterminant = 1 / (planeV.x * camDir.y - camDir.x * planeV.y);
  int scWidth = _renderer->screenWidth();
  int scHeight = _renderer->screenHeight();
  ic1 *= ideterminant;
  ic2 *= ideterminant;
  float fakeEyeHeight = 1.f;
  // far to near
  for (auto it = entities.rbegin(); it != entities.rend(); ++it) {
    const EntityDistance &e = *it;
    vec2f entityRelPos = _sceneManager->entityAtId(e.id).transform().position -
                         cam->follow().position;
    entityRelPos = ic1 * entityRelPos.x + ic2 * entityRelPos.y;
    if (entityRelPos.y <= 0.1f) {
      continue; // e either is the cam, or too close to it.
    }
    float f_height = scHeight / entityRelPos.y;
    float f_texBot =
        scHeight / 2.f + (scHeight / 2.f) * (fakeEyeHeight / entityRelPos.y);
    float f_texTop = f_texBot - f_height;
    int texBot = static_cast<int>(f_texBot);
    int texTop = static_cast<int>(f_texTop);
    int height = texBot - texTop;
    int width = height;
    int screenX = static_cast<int>((scWidth / 2.f) *
                                   (1 + entityRelPos.x / entityRelPos.y));
    std::string eTex = _renderAssetManager->scaledEntityTex(e.id, width, height,
                                                            entityRelPos.y);
    int colwidth = eTex.find('\n');
    int texStart = static_cast<int>(screenX - colwidth / 2.f);
    int texEnd = texStart + colwidth;
    int texX = 0;
    for (int x = texStart; x <= texEnd; x++, texX++) {
      if (x < 0 || x >= scWidth)
        continue;
      if (texX < 0 || texX >= colwidth)
        continue;
      if (entityRelPos.y >= _zBuffer[x])
        continue;
      int texY = 0;
      for (int y = texTop; y <= texBot; y++, texY++) {
        if (y < 0 || y >= scHeight)
          continue;
        if (texY < 0 || texY >= height)
          continue;
        char c = eTex[texY * (colwidth + 1) + texX];
        if (c != ' ')
          screen[y * scWidth + x] = c;
      }
    }
  }
}
GameEngine::~GameEngine() = default;
