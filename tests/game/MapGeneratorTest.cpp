// MI-használat: ez a fájl Claude Code segítségével készült.
// A hallgató felülvizsgálta és átdolgozta; sorszintű elkülönítés nem lehetséges. Lásd: szakdolgozat 3.13.
// Property tests for MapGenerator: instead of fixed expected maps, every seed
// must satisfy the invariants the game relies on. The generator draws from the
// global rand() and does not seed it, so each test seeds with srand(seed) and
// reports the seed on failure through SCOPED_TRACE.
#include "GameSpecific/MapGen/MapGenerator.h"
#include <cstdlib>
#include <gtest/gtest.h>
#include <queue>
#include <vector>

namespace {

// The parameters SceneBuilder::build uses.
constexpr Rect area{0, 0, 50, 50};
constexpr part_params params{.3f, .7f, 10, 10, 20, 20};
constexpr int minWallNeighbors = 5;
constexpr float noise = .35f;
constexpr float enemyDensity = .02f;
constexpr int seedCount = 200;

using Grid = std::vector<std::vector<Tile>>;

bool isFloorAt(const Grid &map, vec2f p) {
  int x = static_cast<int>(p.x);
  int y = static_cast<int>(p.y);
  return y >= 0 && y < static_cast<int>(map.size()) && x >= 0 &&
         x < static_cast<int>(map[y].size()) && map[y][x] == Tile::FLOOR;
}

int countFloor(const Grid &map) {
  int n = 0;
  for (const auto &row : map)
    for (Tile t : row)
      n += t == Tile::FLOOR;
  return n;
}

// Number of FLOOR cells reachable from `start` through FLOOR 4-neighbours.
int reachableFloor(const Grid &map, vec2i start) {
  const int h = static_cast<int>(map.size());
  const int w = static_cast<int>(map[0].size());
  if (map[start.y][start.x] != Tile::FLOOR)
    return 0;
  std::vector<std::vector<bool>> seen(h, std::vector<bool>(w, false));
  std::queue<vec2i> q;
  q.push(start);
  seen[start.y][start.x] = true;
  int count = 0;
  const int dx[] = {1, -1, 0, 0};
  const int dy[] = {0, 0, 1, -1};
  while (!q.empty()) {
    vec2i c = q.front();
    q.pop();
    ++count;
    for (int i = 0; i < 4; ++i) {
      int nx = c.x + dx[i], ny = c.y + dy[i];
      if (nx < 0 || ny < 0 || nx >= w || ny >= h || seen[ny][nx] ||
          map[ny][nx] != Tile::FLOOR)
        continue;
      seen[ny][nx] = true;
      q.push({nx, ny});
    }
  }
  return count;
}

vec2f playerSpawn(const MapGenerator &mg) {
  for (const SpawnPoint &sp : mg.spawnPoints())
    if (sp.type == SpawnType::PLAYER)
      return sp.pos;
  return {-1.f, -1.f};
}

} // namespace

TEST(MapGenerator, BorderIsAllWall) {
  for (int seed = 0; seed < seedCount; ++seed) {
    SCOPED_TRACE(seed);
    // Arrange
    srand(seed);
    // Act
    MapGenerator mg(area, params, minWallNeighbors, noise);
    const Grid &map = mg.map();
    // Assert
    const int h = static_cast<int>(area.height);
    const int w = static_cast<int>(area.width);
    ASSERT_EQ(static_cast<int>(map.size()), h);
    for (int x = 0; x < w; ++x) {
      EXPECT_EQ(map[0][x], Tile::WALL) << "top, x=" << x;
      EXPECT_EQ(map[h - 1][x], Tile::WALL) << "bottom, x=" << x;
    }
    for (int y = 0; y < h; ++y) {
      EXPECT_EQ(map[y][0], Tile::WALL) << "left, y=" << y;
      EXPECT_EQ(map[y][w - 1], Tile::WALL) << "right, y=" << y;
    }
  }
}

TEST(MapGenerator, EveryFloorCellIsReachableFromThePlayerSpawn) {
  for (int seed = 0; seed < seedCount; ++seed) {
    SCOPED_TRACE(seed);
    // Arrange
    srand(seed);
    MapGenerator mg(area, params, minWallNeighbors, noise);
    mg.generateSpawnPoints(enemyDensity, 1);
    vec2f spawn = playerSpawn(mg);
    ASSERT_TRUE(isFloorAt(mg.map(), spawn));
    // Act
    int reachable = reachableFloor(
        mg.map(), {static_cast<int>(spawn.x), static_cast<int>(spawn.y)});
    // Assert
    EXPECT_EQ(reachable, countFloor(mg.map()));
  }
}

TEST(MapGenerator, SpawnPointsHaveOnePlayerAtMostOneBossAndLieOnFloor) {
  for (int seed = 0; seed < seedCount; ++seed) {
    SCOPED_TRACE(seed);
    // Arrange
    srand(seed);
    MapGenerator mg(area, params, minWallNeighbors, noise);
    // Act
    mg.generateSpawnPoints(enemyDensity, 1);
    // Assert
    int players = 0, bosses = 0;
    for (const SpawnPoint &sp : mg.spawnPoints()) {
      players += sp.type == SpawnType::PLAYER;
      bosses += sp.type == SpawnType::BOSS;
      EXPECT_TRUE(isFloorAt(mg.map(), sp.pos))
          << "spawn at " << sp.pos.x << "," << sp.pos.y;
    }
    EXPECT_EQ(players, 1);
    EXPECT_LE(bosses, 1);
  }
}

TEST(MapGenerator, PatrolPointsLieOnFloor) {
  for (int seed = 0; seed < seedCount; ++seed) {
    SCOPED_TRACE(seed);
    // Arrange
    srand(seed);
    MapGenerator mg(area, params, minWallNeighbors, noise);
    mg.generateSpawnPoints(enemyDensity, 1);
    // Act
    std::vector<vec2f> patrol =
        mg.generatePatrolPoints(playerSpawn(mg), 3);
    // Assert
    for (const vec2f &p : patrol)
      EXPECT_TRUE(isFloorAt(mg.map(), p)) << "patrol at " << p.x << "," << p.y;
  }
}

TEST(MapGenerator, SameSeedGivesIdenticalMapAndSpawns) {
  for (int seed = 0; seed < seedCount; ++seed) {
    SCOPED_TRACE(seed);
    // Arrange + Act
    srand(seed);
    MapGenerator a(area, params, minWallNeighbors, noise);
    a.generateSpawnPoints(enemyDensity, 1);
    srand(seed);
    MapGenerator b(area, params, minWallNeighbors, noise);
    b.generateSpawnPoints(enemyDensity, 1);
    // Assert
    EXPECT_TRUE(a.map() == b.map());
    ASSERT_EQ(a.spawnPoints().size(), b.spawnPoints().size());
    for (size_t i = 0; i < a.spawnPoints().size(); ++i) {
      EXPECT_EQ(a.spawnPoints()[i].type, b.spawnPoints()[i].type);
      EXPECT_TRUE(a.spawnPoints()[i].pos == b.spawnPoints()[i].pos);
    }
  }
}
