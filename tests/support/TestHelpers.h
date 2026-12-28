// MI-használat: ez a fájl Claude Code segítségével készült.
// A hallgató felülvizsgálta és átdolgozta; sorszintű elkülönítés nem lehetséges. Lásd: szakdolgozat 3.13.
#ifndef TQ_TEST_HELPERS_H
#define TQ_TEST_HELPERS_H

#include "Entity.h"
#include "SceneManager.h"
#include "ScriptedController.h"
#include <memory>
#include <string>
#include <utility>
#include <vector>

struct EntityOpts {
  int hp = 100;
  int dmg = 20;
  float collisionRadius = 0.2f;
  float hitRadius = 0.3f;
  bool isPlayer = false;
  float fovDeg = 90.f;
  float viewDistance = 10.f;
};

// Entity with a 1x1 texture ("x\n") and the given controller.
inline Entity makeEntity(vec2f pos, float angle,
                         std::unique_ptr<IBehaviorController> ctrl,
                         EntityOpts o = {}) {
  std::string tex = "x\n";
  return Entity(std::move(ctrl), Transform{pos, angle}, &tex, o.hp, o.hp, o.dmg,
                o.collisionRadius, o.hitRadius, o.isPlayer, o.fovDeg,
                o.viewDistance);
}

// Entity driven and observed through a test-owned ControllerScript.
inline Entity makeEntity(vec2f pos, float angle, ControllerScript &script,
                         EntityOpts o = {}) {
  return makeEntity(pos, angle, std::make_unique<ScriptedController>(script),
                    o);
}

struct MapData {
  std::string map;
  int w;
  int h;
};

// Rows of equal length, e.g. {"#####", "#...#", "#####"}; '.' is floor.
inline MapData makeMap(const std::vector<std::string> &rows) {
  MapData m{"", static_cast<int>(rows.at(0).size()),
            static_cast<int>(rows.size())};
  for (const std::string &row : rows)
    m.map += row;
  return m;
}

// Shading variant i of shadingVariants() is filled with testShades[i], so a
// sampled char tells which variant was used.
inline const std::string testShades = "01234567";

// 8 shading variants of a 4x4 texture, brightest first.
inline std::vector<std::string> shadingVariants() {
  std::vector<std::string> v;
  for (int i = 0; i < 8; ++i) {
    const std::string row = std::string(4, testShades[i]) + "\n";
    v.push_back(row + row + row + row);
  }
  return v;
}

// Walls on the border, floor inside.
inline MapData room(int w, int h) {
  std::vector<std::string> rows(h, "#" + std::string(w - 2, '.') + "#");
  rows.front() = rows.back() = std::string(w, '#');
  return makeMap(rows);
}

// SceneManager is not movable, so tests set the map up in place.
inline void loadMap(SceneManager &scene, const MapData &data) {
  std::string map = data.map;
  scene.initializeNewMap(map, data.w, data.h);
}

#endif // TQ_TEST_HELPERS_H
