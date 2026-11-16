#ifndef ENGINECORE_H
#define ENGINECORE_H

#include "IInputHandler.h"
#include "IRenderer.h"
#include "RenderAssetManager.h"
#include "SceneManager.h"
#include "UIManager.h"
#include <functional>
#include <memory>
#include <optional>
#include <vector>

class GameEngine {
public:
 
  GameEngine(std::unique_ptr<IRenderer> renderer,
                       std::unique_ptr<IInputHandler> inputhandler);
  void run_game();
  // Scene-less frame loop for menus: polls input, calls `onFrame`, flushes the
  // UI overlays and renders. Returns when `onFrame` returns false.
  void runMenu(const std::function<bool()> &onFrame);
  ~GameEngine();

  void setScene(const std::shared_ptr<SceneManager> &sc_man);

  void enableDistanceShading(bool enabled);
  void setDistanceShadingThresholds(const std::vector<float> &thresholds);
  vec2i screenSize();

  SceneManager &sceneMan();
  IInputHandler &inputHandler();
  UIManager &uiMan();

  void setOnSceneOver(std::function<void()> callback);
  void setPostSceneOver(std::function<void()> callback);
  // Called once per frame while the scene is running, after the scene has
  // been processed and before the UI overlays are flushed. Gets the frame's
  // delta time in seconds.
  void setOnFrame(std::function<void(float)> callback);

  GameEngine() = delete;
  GameEngine(const GameEngine &g) = delete;
  GameEngine &operator=(const GameEngine &) = delete;
  GameEngine(GameEngine &) = delete;
  GameEngine &operator=(GameEngine &&) = delete;

private:
  void RayCastingProcess(const Camera *cam);
  void EntityProjectionProcess(const Camera *cam);
  void RenderCol(int ceiling, int floor, int col, int screenWidth,
                 int screenHeight, const std::string &toRender);
  // scene
  void applyPendingScene();
  void createDebugOverlay();
  void updateDebugOverlay(const Camera *cam, float dt);
  UIElementHandle _debugHandle = -1;
  std::shared_ptr<SceneManager> _sceneManager; // active
  std::shared_ptr<SceneManager> _pendingScene; // applied at loop top
  std::function<void()> _sceneOverCb;
  std::function<void()> _postSceneOverCb;
  std::function<void(float)> _onFrameCb;

  // rendering vars and consts
  bool _shadingEnabled = false;
  std::vector<float> _shadingThresholds;
  bool _engineRunning = false;
  bool _sceneOverFired = false;

  std::unique_ptr<IRenderer> _renderer;
  std::unique_ptr<IInputHandler> _inputHandler;
  char *screen = nullptr; // allocated in run_game
  std::optional<RenderAssetManager> _renderAssetManager;
  std::unique_ptr<UIManager> _uimanager;
  std::vector<float> _zBuffer;
};

#endif // ENGINECORE_H
