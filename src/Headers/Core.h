#ifndef ENGINECORE_H
#define ENGINECORE_H

#include "IInputHandler.h"
#include "IRenderer.h"
#include "RenderAssetManager.h"
#include "SceneManager.h"
#include "UIManager.h"
#include <memory>
#include <optional>
#include <vector>

class GameEngine {
public:
 
  GameEngine(std::unique_ptr<IRenderer> renderer,
                       std::unique_ptr<IInputHandler> inputhandler);
  ~GameEngine();

  // One frame is update(dt), then render(dt); the caller owns the loop and the
  // clock, and may do its own per-frame work between the two calls.
  void update(float dt);
  // Draws the scene if one is set and not over   
  void render(float dt);

  // Takes effect at the start of the next update(), which throws if the scene
  // has no camera or no map.
  void setScene(std::unique_ptr<SceneManager> sc_man);

  void enableDistanceShading(bool enabled);
  void setDistanceShadingThresholds(const std::vector<float> &thresholds);
  vec2i screenSize();
  // Camera position, angle and fps in the top left corner. Off by default.
  void setDebugOverlay(bool enabled);
  bool debugOverlay() const { return _debugEnabled; }

  SceneManager &sceneMan();
  IInputHandler &inputHandler();
  UIManager &uiMan();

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
  bool _debugEnabled = false;
  std::unique_ptr<SceneManager> _sceneManager; // active
  std::unique_ptr<SceneManager> _pendingScene; // applied at loop top

  // rendering vars and consts
  bool _shadingEnabled = false;
  std::vector<float> _shadingThresholds;

  std::unique_ptr<IRenderer> _renderer;
  std::unique_ptr<IInputHandler> _inputHandler;
  std::unique_ptr<char[]> screen; // allocated in the constructor
  std::optional<RenderAssetManager> _renderAssetManager;
  std::unique_ptr<UIManager> _uimanager;
  std::vector<float> _zBuffer;
};

#endif // ENGINECORE_H
