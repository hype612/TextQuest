#ifndef CELLULARAUTOMATA_H
#define CELLULARAUTOMATA_H

#include "Rect.h"
#include <vector>

enum class Tile { FLOOR, WALL };

class CellularAutomata {
public:
  // NOTE: The constructor creates the whole tree
  //       Rename?
  CellularAutomata(int min_wall_neighbor_c, float noise_distribution,
                   const Rect &area);

  // Starts from the given grid instead of random noise.
  // Throws std::invalid_argument if `initial` is empty or its rows differ in
  // length.
  CellularAutomata(int min_wall_neighbor_c,
                   std::vector<std::vector<Tile>> initial);

  void advanceGeneration();

  const std::vector<std::vector<Tile>> &currentGen() const { return _currGen; }

private:
  int countWallNeighbors(int x, int y) const;

  Rect _rect;
  int _min_w_nb_c;
  std::vector<std::vector<Tile>> _prevGen;
  std::vector<std::vector<Tile>> _currGen;
};

#endif // CELLULARAUTOMATA_H
