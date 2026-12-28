// MI-használat: ez a fájl Claude Code segítségével készült.
// A hallgató felülvizsgálta és átdolgozta; sorszintű elkülönítés nem lehetséges. Lásd: szakdolgozat 3.13.
// Tests for the ray-casting renderer and the sprite depth test. Both are private
// to GameEngine, so each test renders a small hand-made scene through
// GameEngine::render and inspects the frame FakeRenderer received.
//
// Geometry used by the expected values (see Core.cpp):
//  - angle 0 looks towards +y (down the map rows), and +x is on screen right.
//  - with the default 90 degree fov, screen column x casts the ray
//    direction + plane * c, where c = 2x / width - 1 and |plane| = tan(45) = 1.
//  - the ray parameter is the distance perpendicular to the camera plane.
//  - a wall at distance d is int(H / d) rows tall, and its first row is
//    H / 2 - int(H / d) / 2.
// All wall textures are one repeated letter that the floor shading ("#x.- ")
// never produces.
#include "Core.h"
#include "FakeRenderer.h"
#include "ScriptedInput.h"
#include "TestHelpers.h"
#include <algorithm>
#include <gtest/gtest.h>
#include <memory>
#include <numbers>
#include <string>
#include <vector>

namespace {

constexpr int kWidth = 80;
constexpr int kHeight = 24;
constexpr int kCentre = kWidth / 2; // c = 0, the ray along the view direction
constexpr float kDt = 0.016f;
constexpr float kHalfPi = std::numbers::pi_v<float> / 2.f;

struct Frame {
  std::vector<char> cells;
  int width, height;

  char at(int x, int y) const { return cells.at(y * width + x); }
  std::string row(int y) const {
    return std::string(cells.begin() + y * width,
                       cells.begin() + (y + 1) * width);
  }
  std::string column(int x) const {
    std::string col;
    for (int y = 0; y < height; ++y)
      col += at(x, y);
    return col;
  }
};

// A column whose wall covers exactly the rows [top, top + rows).
void expectWallRows(const Frame &f, int x, int top, int rows) {
  SCOPED_TRACE("column " + std::to_string(x));
  const std::string col = f.column(x);
  EXPECT_EQ(std::count(col.begin(), col.end(), 'W'), rows);
  EXPECT_EQ(col.substr(top, rows), std::string(rows, 'W'));
}

int wallCount(const Frame &f, int x) {
  const std::string col = f.column(x);
  return static_cast<int>(std::count(col.begin(), col.end(), 'W'));
}

// A scene whose camera follows a test-owned Transform. '#' is textured with 'W'.
// The engine takes ownership of a scene, so every render() builds a new one.
struct TestScene {
  MapData map;
  Transform eye;
  ControllerScript script;
  std::vector<vec2f> sprites;

  TestScene(const MapData &map, Transform camera) : map(map), eye(camera) {}

  // An entity drawn as a block of 'S'.
  void addSprite(vec2f pos) { sprites.push_back(pos); }

  std::unique_ptr<SceneManager> build() {
    auto scene = std::make_unique<SceneManager>();
    loadMap(*scene, map);
    const std::string row = "WWWW\n";
    std::string wall = row + row + row + row;
    scene->uploadTextureForWall('#', wall);
    scene->setCameraFollow(eye);
    for (const vec2f &pos : sprites) {
      std::string tex = "S\n";
      Entity e(std::make_unique<ScriptedController>(script),
               Transform{pos, 0.f}, &tex, 100, 100, 20, 0.2f, 0.3f, false, 90.f,
               10.f);
      scene->AddEntity(e);
    }
    return scene;
  }

  Frame render(int width = kWidth, int height = kHeight) {
    auto renderer = std::make_unique<FakeRenderer>(width, height);
    FakeRenderer *fake = renderer.get();
    GameEngine engine(std::move(renderer), std::make_unique<ScriptedInput>());
    engine.setScene(build());
    engine.update(kDt);
    engine.render(kDt);
    EXPECT_EQ(fake->overwriteCount, 1);
    return Frame{fake->lastBuffer, width, height};
  }
};

// Floor everywhere.
MapData openMap(int w, int h) {
  return makeMap(std::vector<std::string>(h, std::string(w, '.')));
}

} // namespace

// =============
//  Walls
// =============

TEST(RayCaster, WallStraightAheadSitsBetweenCeilingAndFloor) {
  // room(13, 7): the far wall face is at y = 6, so d = 6 - 4 = 2.
  TestScene s(room(13, 7), {{6.5f, 4.f}, 0.f});

  Frame f = s.render();

  // int(24 / 2) = 12 rows, starting at 12 - 6 = 6.
  expectWallRows(f, kCentre, 6, 12);
  EXPECT_EQ(f.row(0), std::string(kWidth, ' '));           // ceiling
  EXPECT_EQ(f.row(kHeight - 1), std::string(kWidth, '#')); // nearest floor
}

TEST(RayCaster, FloorStartsDirectlyBelowTheWall) {
  TestScene s(room(13, 7), {{6.5f, 4.f}, 0.f}); // wall rows 6..17

  Frame f = s.render();

  expectWallRows(f, kCentre, 6, 12);
  EXPECT_EQ(f.at(kCentre, 18), '.'); // floor ramp, not a blank row
}

TEST(RayCaster, NearerWallIsTaller) {
  TestScene nearScene(room(13, 7), {{6.5f, 5.f}, 0.f}); // d = 6 - 5 = 1
  TestScene farScene(room(13, 7), {{6.5f, 3.f}, 0.f});  // d = 6 - 3 = 3

  Frame nearFrame = nearScene.render();
  Frame farFrame = farScene.render();

  // d = 1 fills the screen; d = 3 gives 24 / 3 = 8 rows from 12 - 4 = 8.
  expectWallRows(nearFrame, kCentre, 0, kHeight);
  expectWallRows(farFrame, kCentre, 8, 8);
}

TEST(RayCaster, FlatWallSeenHeadOnHasTheSameHeightInEveryColumn) {
  // d = 4. The outermost ray (c = -1) drifts 4 cells sideways and so still hits
  // the far wall of the 13 wide room. Using the Euclidean ray length instead
  // (4 * sqrt(2) at the edge) would give 4 rows there instead of 6.
  TestScene s(room(13, 7), {{6.5f, 2.f}, 0.f});

  Frame f = s.render();

  // int(24 / 4) = 6 rows from 12 - 3 = 9.
  for (int x = 0; x < kWidth; ++x)
    expectWallRows(f, x, 9, 6);
}

// =============
//  Rotation
// =============

TEST(RayCaster, TurningNinetyDegreesBringsASideWallStraightAhead) {
  // The only wall is the map column x = 8, 3.5 to the +x side of the camera.
  std::vector<std::string> rows(13, "........#....");
  TestScene s(makeMap(rows), {{4.5f, 6.5f}, 0.f});

  Frame before = s.render();
  s.eye.angle = kHalfPi; // direction (1, 0)
  Frame after = s.render();
  s.eye.angle = -kHalfPi; // direction (-1, 0), the wall is behind
  Frame away = s.render();

  // Looking along +y: nothing on the left half. The rightmost ray (c = 0.975)
  // hits at d = 3.5 / 0.975 = 3.59, which is int(6.69) = 6 rows.
  for (int x = 0; x <= kCentre; ++x)
    EXPECT_EQ(wallCount(before, x), 0) << "column " << x;
  expectWallRows(before, kWidth - 1, 9, 6);

  // Facing it: d = 3.5 in every column, int(24 / 3.5) = 6 rows from 9.
  for (int x = 0; x < kWidth; ++x) {
    expectWallRows(after, x, 9, 6);
    EXPECT_EQ(wallCount(away, x), 0) << "column " << x;
  }
}

// =============
//  Open space
// =============

// For the two range tests the screen is 200 rows tall, so that walls around the
// 50 unit limit are still some rows high: int(200 / 49) = 4 and
// int(200 / 60) = 3. The map is wide enough (+-62 cells) that no ray leaves it
// sideways first. The camera is at y = 1, so a wall in row r has d = r - 1.
namespace {

constexpr int kTall = 200;

MapData wallAcrossRow(int wallRow) {
  std::vector<std::string> rows(70, std::string(125, '.'));
  rows.at(wallRow) = std::string(125, '#');
  return makeMap(rows);
}

} // namespace

TEST(RayCaster, WallJustInsideTheMaximumRayLengthIsDrawnInEveryColumn) {
  TestScene s(wallAcrossRow(50), {{62.5f, 1.f}, 0.f}); // d = 49

  Frame f = s.render(kWidth, kTall);

  for (int x = 0; x < kWidth; ++x)
    expectWallRows(f, x, 98, 4); // from 100 - 2
}

// The range is [0, 50): the limit itself is already out of range.
TEST(RayCaster, WallExactlyAtTheMaximumRayLengthIsNotDrawn) {
  TestScene s(wallAcrossRow(51), {{62.5f, 1.f}, 0.f}); // d = 50

  Frame f = s.render(kWidth, kTall);

  for (int x = 0; x < kWidth; ++x)
    EXPECT_EQ(wallCount(f, x), 0) << "column " << x;
}

TEST(RayCaster, MapWithoutWallsShowsOnlyCeilingAndFloor) {
  TestScene s(openMap(5, 5), {{2.5f, 2.5f}, 0.f});
  // Rows 0..12 are blank. Below, b = 1 - (y - 12) / 12 picks the floor char:
  // b < 0.25 '#', < 0.5 'x', < 0.75 '.', < 0.9 '-', else ' '.
  const std::string rowChars = "             " // rows 0..12
                               " --...xxx##";  // rows 13..23

  for (float angle : {0.f, 0.7f, kHalfPi, 2.f * kHalfPi, -kHalfPi}) {
    SCOPED_TRACE(angle);
    s.eye.angle = angle;

    Frame f = s.render();

    for (int y = 0; y < kHeight; ++y)
      EXPECT_EQ(f.row(y), std::string(kWidth, rowChars[y])) << "row " << y;
  }
}

// =============
//  Sprites and the depth buffer
// =============

// A sprite at distance d is drawn int(H / d) rows tall and equally wide, with
// its bottom at H / 2 + (H / 2) / d and its centre at (W / 2) * (1 + side / d).
// At d = 4: rows 9..14, 6 columns.

TEST(RayCaster, SpriteIsHiddenOnlyWhenAWallIsInFrontOfIt) {
  std::vector<std::string> rows(9, "#...........#");
  rows.front() = rows.back() = "#############";
  TestScene open(makeMap(rows), {{6.5f, 1.f}, 0.f});
  rows[3] = "#############"; // d = 2, between camera and sprite
  TestScene blocked(makeMap(rows), {{6.5f, 1.f}, 0.f});
  open.addSprite({6.5f, 5.f}); // d = 4, centre column 40, columns 37..42
  blocked.addSprite({6.5f, 5.f});

  Frame seen = open.render();
  Frame hidden = blocked.render();

  EXPECT_EQ(std::count(seen.cells.begin(), seen.cells.end(), 'S'), 6 * 6);
  for (int y = 9; y <= 14; ++y)
    EXPECT_EQ(seen.row(y).substr(37, 6), "SSSSSS") << "row " << y;
  EXPECT_EQ(std::count(hidden.cells.begin(), hidden.cells.end(), 'S'), 0);
}

TEST(RayCaster, WallCoversOnlyTheSpriteColumnsItOverlaps) {
  // A one cell pillar at x = 6..7, d = 2. Its right edge is at
  // c = (7 - 6.51) / 2 = 0.245, so it covers the screen up to column 49.
  std::vector<std::string> rows(9, "#...........#");
  rows.front() = rows.back() = "#############";
  rows[3][6] = '#';
  TestScene s(makeMap(rows), {{6.51f, 1.f}, 0.f});
  // 1.05 to the side at d = 4: centre int(40 * (1 + 1.05 / 4)) = 50, so the
  // sprite spans columns 47..52.
  s.addSprite({7.56f, 5.f});

  Frame f = s.render();

  EXPECT_EQ(std::count(f.cells.begin(), f.cells.end(), 'S'), 3 * 6);
  for (int y = 9; y <= 14; ++y) {
    EXPECT_EQ(f.row(y).substr(47, 3), "WWW") << "row " << y;
    EXPECT_EQ(f.row(y).substr(50, 3), "SSS") << "row " << y;
  }
}

// =============
//  Cell boundaries
// =============

TEST(RayCaster, CameraOnACellBoundaryLookingBackwardsSeesTheTrueDistance) {
  // The wall face is at x = 1 and the camera looks towards -x. Just before and
  // exactly on the boundary x = 3, d is about 2: int(24 / d) = 12 rows.
  TestScene s(room(7, 5), {{2.999f, 2.5f}, -kHalfPi});

  Frame beside = s.render(); // d = 1.999
  s.eye.position.x = 3.f;
  Frame on = s.render(); // d = 2

  expectWallRows(beside, kCentre, 6, 12);
  expectWallRows(on, kCentre, 6, 12);
}
