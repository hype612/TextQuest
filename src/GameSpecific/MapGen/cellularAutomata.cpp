#include "cellularAutomata.hpp"
#include "Logger.h"

#include <cstdlib>
#include <ostream>
#include <stdexcept>
#include <utility>

CellularAutomata::CellularAutomata(int min_wall_neighbor_c,
                                   float noise_distribution, const Rect &area)
    : CellularAutomata(min_wall_neighbor_c,
                       std::vector<std::vector<Tile>>(
                           area.height, std::vector<Tile>(area.width))) {
  int noise_threshold = static_cast<int>(noise_distribution * 100);
  for (int y = 0; y < static_cast<int>(area.height); y++) {
    for (int x = 0; x < static_cast<int>(area.width); x++) {
      _currGen[y][x] = (rand() % 100 < noise_threshold) ? Tile::WALL : Tile::FLOOR;
    }
  }
}

CellularAutomata::CellularAutomata(int min_wall_neighbor_c,
                                   std::vector<std::vector<Tile>> initial)
    : _rect{}, _min_w_nb_c(min_wall_neighbor_c), _currGen(std::move(initial)) {
  if (_currGen.empty() || _currGen[0].empty()) {
    Logger::GetInstance()->log("CellularAutomata: initial grid is empty", LogType::CORE, LogLevel::ERROR);
    throw std::invalid_argument("CellularAutomata: initial grid is empty");
  }
  for (const std::vector<Tile> &row : _currGen) {
    if (row.size() != _currGen[0].size()) {
      Logger::GetInstance()->log("CellularAutomata: initial grid is ragged", LogType::CORE, LogLevel::ERROR);
      throw std::invalid_argument("CellularAutomata: initial grid is ragged");
    }
  }
  _rect = Rect{0, 0, static_cast<unsigned>(_currGen[0].size()),
               static_cast<unsigned>(_currGen.size())};
  _prevGen.assign(_rect.height, std::vector<Tile>(_rect.width));
}

void CellularAutomata::advanceGeneration() {
  // Move curr => prev
  std::swap(_currGen, _prevGen);
  // read from prev and write to curr
  for (int y = 0; y < static_cast<int>(_rect.height); y++) {
    for (int x = 0; x < static_cast<int>(_rect.width); x++) {
      // check neighbors
      if (countWallNeighbors(x, y) >= _min_w_nb_c) {
        _currGen[y][x] = Tile::WALL;
      } else {
        // Intentionally not resetting to FLOOR: leaving the stale
        // (pre-swap) value makes walls "sticky" across generations,
        // producing coherent cave blobs instead of collapsing to noise.
      }
    }
  }
}

int CellularAutomata::countWallNeighbors(int x, int y) const {
  int c = 0;
  for (int rel_x = -1; rel_x <= 1; rel_x++) {
    for (int rel_y = -1; rel_y <= 1; rel_y++) {
      if (rel_x == 0 && rel_y == 0)
        continue;
      int abs_x = x + rel_x;
      int abs_y = y + rel_y;
      if (abs_x < 0 || abs_x >= static_cast<int>(_rect.width) || abs_y < 0 ||
          abs_y >= static_cast<int>(_rect.height)) {
        c++;
      } else if (_prevGen[abs_y][abs_x] == Tile::WALL) {
        c++;
      }
    }
  }
  return c;
}
