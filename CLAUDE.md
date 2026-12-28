# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Overview

TextQuest is a terminal game/game engine (C++23) that renders a Wolfenstein-style ray-cast 3D view entirely with ASCII characters, drawn through **notcurses**. All computation is on the CPU (a GPU migration is planned).

## Build & run

```sh
make            # optimized build (-O2) -> ./tq, objects in build/
make debug      # ASan + UBSan build (-O1) -> ./tq-debug, objects in build-debug/
make clean
./tq            # run from the repo root
```

- Dependencies: `notcurses-core` (via pkg-config).
- The Makefile tracks header dependencies via `-MMD -MP` (`.d` files next to the objects), so editing a header rebuilds only the files that include it. If the Makefile itself or the flags change, run `make clean`.
- New `.cpp` files anywhere under `src/` are picked up automatically (`find src -name '*.cpp'`). `-Isrc/Headers` is on the include path, but `src/GameSpecific/Headers/` is not, so those files use relative includes.
- Tests (GoogleTest, found through pkg-config): `make test` builds and runs `build/tests/tq-engine-tests` (links the engine lib only) and `build/tests/tq-game-tests` (game + engine libs) from the repo root; `make test-debug` does the same with ASan/UBSan. Tests live in `tests/engine/`, `tests/game/`, with shared fakes in `tests/support/` and tiny textures in `tests/fixtures/Textures/`. Tests use only public APIs and never touch notcurses. There is no linter config. The plan is in `TESTING_TODO.md`.
- Run from the repo root: `Logger` writes to `./logs/{common,core,input,render,texprep,scene}.log` (truncated each run), and `TextQuestCore` gives `SceneBuilder` the texture root `Resources/Textures/`, a path relative to the working directory, so it must be run from the repo root.
- Controls (see `NotcursesInputHandler.cpp`): `w/s` forward/back, `a/d` strafe, `q/e` turn, `i` shoot, `n` debug overlay (off by default), `x` quit. Key release events are used, so the terminal needs the kitty keyboard protocol; `~NotcursesInputHandler` pops that mode on exit.
- Only the Linux/notcurses path exists. There is no ncurses/curses dependency (no `-lncursesw`, no `ncurses.h`), and there are no `Windows*` or `NCurses*` files.

## Texture pipeline

Textures are plain-text ASCII art generated offline from images:

- `Resources/TexGen.py` (run via `Resources/run_texgen.fish` from inside `Resources/`, uses `Resources/venv` with Pillow) converts every image in `Resources/TextureSource/` into `Resources/Textures/<Name>/<Name>lv0.txt … lv7.txt`: 8 progressively darker variants for distance shading, with power-of-2 dimensions.
- At runtime, `SceneBuilder::loadTextureVec(name)` reads `<textureRoot>/<name>` into a `stem -> contents` map (`readTextureDir`), sorts the keys so that `lv0` (brightest) comes first, and returns the vector. It is passed to `uploadTextureVecForWall` (wall map char) or an `Entity` constructor.
- Texture format: rows joined with `'\n'`, all the same width; width = index of the first `'\n'`. A space `' '` is transparent for entity sprites.
- `TextureMapper` owns the shading variants ("mipmaps") and does nearest-neighbour sampling. `RenderAssetManager` maps distance to a shading index through thresholds set with `GameEngine::setDistanceShadingThresholds`.

## Architecture

`src/TextQuest.cpp` (`main`) creates the notcurses renderer and input handler and injects them into a `GameEngine` (which only knows `IRenderer` / `IInputHandler`), then constructs a `TextQuestCore` (declared after the engine so it is destroyed first) and calls `TextQuestCore::run()`. `GameEngine::sceneMan()` / `inputHandler()` / `uiMan()` are temporary hooks, pending a proper game-programmer API; `sceneMan()` throws `std::logic_error` while no scene is active.

**Game layer** (`src/GameSpecific/Game/`, no static functions by convention):
- `TextQuestCore` is the flow only: start menu, difficulty pick, seed persistence (`last_seed.txt`; the texture root and the seed file path are constructor arguments with those defaults), `startScene` (also used for retry: drops the HUD, clears the UI, builds a new scene and HUD, hands the scene to the engine), and the game loop (`gameLoop`: owns the clock, calls `GameEngine::update` / `render`, refreshes the HUD, shows the end screen once per scene, `r` retries, `x` quits). It registers the enemy archetypes (game data) on the builder. Its `GameHud` is declared last so it is destroyed first.
- `SceneBuilder` builds a playable scene: `build(seed, difficulty)` returns a `BuiltScene` (the scene plus raw pointers to the player and boss controllers, which are owned by their entities; the boss pointer is null if no boss spawned). It owns the archetype table and difficulty scaling (`spawnEnemy`), map serialization, and texture loading. It keeps no state between builds.
- `GameHud` is per scene: it creates the HUD elements and presenters and attaches them as observers to the controllers in `BuiltScene`. `update(dt)` refreshes the minimap and viewmodel.
- `Menus` holds the modal screens: `showStart`, `showDifficulty` (both run their own `update(0)` / `render(0)` loop and remove their box), and `showEnd(won)`, whose box stays until `hideEnd()` (called by `TextQuestCore::startScene`). `makeBox` draws the shared `=`/`|` frame centered on the screen.

**Frame loop** (`TextQuestCore::gameLoop` owns the loop and the clock; the engine has no callbacks and no key bindings; `src/Core/Core.cpp`): one frame is `GameEngine::update(dt)`, the game's own per-frame work (HUD refresh, end screen, retry, quit), then `GameEngine::render(dt)`. Both work without a scene, which is how the menus use them.

`update(dt)`:
1. Apply a pending scene (`setScene` takes effect here; it throws `std::runtime_error` if the scene has no camera or no map).
2. `IInputHandler::ReceiveInput()` updates key state.
3. If a scene is set and not over, `SceneManager::process(dt)` runs `EntityManager::process`, which goes through `resolveStates` (dead non-player entities are moved to (-1,-1); a dead player instead calls `IEntitySceneChannel::playerDiedNotify()`, which sets `SceneManager::sceneOver()`; after that `update` stops processing the scene), then `resolveMovement`, `resolveProjectiles`, and `resolveVisibility`.

`render(dt)`, when a scene is set and not over (once it is over, the last frame stays on screen):
4. `RayCastingProcess`: a DDA ray per screen column writes wall/floor chars into the engine's `char* screen` buffer and fills `_zBuffer` with one depth value per column.
5. `EntityProjectionProcess`: billboards entity sprites far-to-near using the camera-plane inverse matrix and z-buffer tests per column.
6. `IRenderer::OverwriteBuffer(screen)`.

Then, in every case: the debug overlay is updated (if a scene is set), `PrintBuffer()` (`notcurses_render`), and `UIManager::process(dt)`.

**Scene layer** (`src/Scene/`):
- `SceneManager` owns `EntityManager`, `MapManager`, and an `optional<Camera>`. The camera is created lazily by `setCameraFollow`, and it holds a reference to an entity's `Transform`. The camera and the map must be set before the scene is handed to the engine.
- `SceneManager` implements `IEntitySceneChannel` (`canMoveTo`), which is the only way `EntityManager` can query the map.
- `RenderAssetManager` is a `friend` of `SceneManager`'s ctor and keeps const refs to its `MapManager`/`EntityManager`. It is the rendering side's read-only view of the scene.
- Map: a flat `std::string` indexed `y * width + x`. `'.'` is floor; any other char is a wall whose texture is looked up by that char in `MapManager::_wallTexMappers`.

**Entities**:
- `Entity` is a single concrete class. Per-entity logic is composed in via `std::unique_ptr<IBehaviorController>` (`Tick` returns the desired new position; there are also `onCollision` / `onVisible` / `onHit` hooks). Don't subclass `Entity`. Game-specific controllers live in `src/GameSpecific/`.
- **Entity ID == index in `EntityManager::_entityContainer`.** `addEntity` moves the passed-in entity into the vector and assigns its ID; the caller's object is left moved-from. `removeEntity` doesn't erase anything, it only moves the entity to (-1,-1). Code throughout indexes `_entityContainer[id]` directly, so don't reorder or erase from the vector without reworking IDs (there's a TODO about this).
- Movement is intent-based. All controllers tick first, then intents are validated per axis against walls (`TerrainCollidable`) and other entities' collision radii, firing `onCollision` on both sides.
- Projectiles are hitscan. Only the closest entity along the ray (distance squared, no maximum range) gets `onHit`, and only if `EntityManager::rayBlockedByWall` (a shared DDA raycast, also used by `resolveVisibility`) doesn't find a wall in between.
- Angle convention: direction = `(sin(angle), cos(angle))`.

**UI system** (`src/UIDisplay/`; `UIManager` is owned by `GameEngine`, reachable via `uiMan()`, and flushed each frame by `process()`):
- Responsibilities are split: `UIManager` owns and manages overlays/elements through integer `UIElementHandle`s. `IRenderer` only creates an overlay plane (`createOverlay(Rect, allowOverlap)` returns an `OverlayId`) and replaces its content (`setOverlayContent`, which erases and rewrites the whole plane).
- `UIElement` is a passive, move-only data holder: `design` (static frame) and `content` (spliced into `writableArea`), each with a dirty flag set by `updateDesign` / `updateContent`. It is the only place that tracks dirtiness, and `UIManager::process` writes only dirty parts. There is no behavior object and no per-frame polling.
- UI logic lives in game-side *presenters* (`src/GameSpecific/UIControllers/`), e.g. `HealthBarPresenter`. A presenter implements an observer interface (`IHealthObserver`), holds `UIManager&` plus a `UIElementHandle`, and pushes new lines with `elementAt(h)->updateContent(...)` when the event fires. The event source (`PlayerBehaviorController::onHit`) holds a non-owning observer pointer. Declare presenters after the `GameEngine` in `main` so they are destroyed first.
- `NotcursesRenderer::createOverlay` rejects rects that overlap or touch an existing overlay (unless the element is modal, `UIElement::setModal`, as the end box is) or have non-positive coordinates or size. `main` refuses terminals under 80x24.

**Logging**: `Logger::GetInstance()->log(msg, LogType::X, LogLevel::Y)` (a static singleton). Use it rather than stdout/stderr while the game is running, because notcurses owns the terminal.

## Decisions (2026-11-27)

- **No additional tests for now.** Don't write new ones unless asked.
- **Don't remove methods just because only tests (or nothing) call them.** This is an engine, and they stay as public API. Keep their tests too.
  - Query getters such as `Entity::collisionCooldown()` belong to the public API. The cooldown itself is used by `Entity`'s collision handling.
  - `Entity::texColumnAt` stays: sprites are currently scaled whole (`scaledEntityTex`), and column sampling is the natural basis for drawing only the visible columns later.

Known caveats of texture scaling (noted, not scheduled):
- `scaledTex` maps rows with `y / (height - 1)`, `texColumnAt` with `y / height`. Pick one convention before drawing sprites by column.
- `EntityProjectionProcess` sets sprite `width = height`, ignoring the texture's aspect ratio.
