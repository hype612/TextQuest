// Unit tests for CellularAutomata. The rule tests start from a hand-made grid
// ('#' = wall, '.' = floor) so the expected result can be worked out by hand.
// The noise tests use srand() with a fixed seed.
//
// How advanceGeneration() behaves (and what these tests document):
//  - A cell becomes a wall if its wall-neighbour count (8 neighbours) is at
//    least `min`. Neighbours outside the grid count as walls.
//  - Cells that do not become walls are NOT carried over from the previous
//    generation. They keep the value the grid had two generations ago. For
//    the first advance that is the all-floor scratch grid, so a wall of the
//    starting grid that has too few wall neighbours turns into floor.
#include "GameSpecific/MapGen/cellularAutomata.hpp"
#include <cstdlib>
#include <gtest/gtest.h>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using Grid = std::vector<std::vector<Tile>>;
using Rows = std::vector<std::string>;

Grid makeGrid(const Rows &rows) {
  Grid g;
  for (const std::string &row : rows) {
    std::vector<Tile> line;
    for (char c : row)
      line.push_back(c == '#' ? Tile::WALL : Tile::FLOOR);
    g.push_back(line);
  }
  return g;
}

Rows toRows(const Grid &g) {
  Rows rows;
  for (const std::vector<Tile> &line : g) {
    std::string row;
    for (Tile t : line)
      row += t == Tile::WALL ? '#' : '.';
    rows.push_back(row);
  }
  return rows;
}

double wallFraction(const Grid &g) {
  int walls = 0, total = 0;
  for (const std::vector<Tile> &line : g)
    for (Tile t : line) {
      walls += t == Tile::WALL;
      ++total;
    }
  return static_cast<double>(walls) / total;
}

} // namespace

TEST(CellularAutomata, GridConstructorKeepsTheGivenGridAsFirstGeneration) {
  // Arrange
  Rows start = {"#..", ".#.", "..#"};
  // Act
  CellularAutomata ca(3, makeGrid(start));
  // Assert
  EXPECT_EQ(toRows(ca.currentGen()), start);
}

TEST(CellularAutomata, FirstGenerationTurnsCellsWithEnoughWallNeighboursIntoWalls) {
  // Arrange: wall neighbour counts (out-of-range neighbours included) are
  //   6 5 6 5 6
  //   5 3 5 3 5
  //   6 5 8 5 6
  //   5 3 5 3 5
  //   6 5 6 5 6
  CellularAutomata ca(5, makeGrid({".....",
                                   ".###.",
                                   ".###.",
                                   ".###.",
                                   "....."}));
  // Act
  ca.advanceGeneration();
  // Assert: count >= 5 -> wall. The starting walls (1,1), (3,1), (1,3) and
  // (3,3) have only 3 wall neighbours, so they become floor.
  EXPECT_EQ(toRows(ca.currentGen()), (Rows{"#####",
                                          "#.#.#",
                                          "#####",
                                          "#.#.#",
                                          "#####"}));
}

TEST(CellularAutomata, WallWithTooFewNeighboursVanishesThenReturnsTwoGenerationsLater) {
  // Arrange: a single wall in the middle of an empty 5x5 grid, min = 4
  CellularAutomata ca(4, makeGrid({".....",
                                   ".....",
                                   "..#..",
                                   ".....",
                                   "....."}));
  // Act + Assert: generation 1 is built on the all-floor scratch grid, so the
  // lone wall (no wall neighbours) is gone
  ca.advanceGeneration();
  EXPECT_EQ(ca.currentGen()[2][2], Tile::FLOOR);
  // generation 2 is built on the starting grid again, so it is back
  ca.advanceGeneration();
  EXPECT_EQ(ca.currentGen()[2][2], Tile::WALL);
}

TEST(CellularAutomata, CornerCellCountsFiveOutOfRangeNeighboursAsWalls) {
  // Arrange: an empty grid, so only out-of-range neighbours count.
  // A corner has 5 of them, and min = 5 is reached only by the corners.
  CellularAutomata ca(5, makeGrid({".....",
                                   ".....",
                                   ".....",
                                   ".....",
                                   "....."}));
  // Act
  ca.advanceGeneration();
  // Assert
  EXPECT_EQ(toRows(ca.currentGen()), (Rows{"#...#",
                                          ".....",
                                          ".....",
                                          ".....",
                                          "#...#"}));
}

TEST(CellularAutomata, EdgeCellCountsThreeOutOfRangeNeighboursAsWalls) {
  // Arrange: an empty grid, min = 3: reached by the border cells (edge 3,
  // corner 5), not by the interior (0)
  CellularAutomata ca(3, makeGrid({".....",
                                   ".....",
                                   ".....",
                                   ".....",
                                   "....."}));
  // Act
  ca.advanceGeneration();
  // Assert
  EXPECT_EQ(toRows(ca.currentGen()), (Rows{"#####",
                                          "#...#",
                                          "#...#",
                                          "#...#",
                                          "#####"}));
}

TEST(CellularAutomata, InteriorCellsHaveNoOutOfRangeNeighbours) {
  // Arrange: an empty grid, min = 6 is more than any border cell can reach
  CellularAutomata ca(6, makeGrid({".....",
                                   ".....",
                                   ".....",
                                   ".....",
                                   "....."}));
  // Act
  ca.advanceGeneration();
  // Assert
  EXPECT_EQ(toRows(ca.currentGen()), (Rows{".....",
                                          ".....",
                                          ".....",
                                          ".....",
                                          "....."}));
}

TEST(CellularAutomata, EmptyGridThrows) {
  EXPECT_THROW(CellularAutomata(3, Grid{}), std::invalid_argument);
  EXPECT_THROW(CellularAutomata(3, Grid{{}}), std::invalid_argument);
}

TEST(CellularAutomata, RaggedGridThrows) {
  EXPECT_THROW(CellularAutomata(3, makeGrid({"...", "..", "..."})),
               std::invalid_argument);
}

TEST(CellularAutomata, NoiseConstructorWithZeroAreaThrows) {
  EXPECT_THROW(CellularAutomata(3, .35f, Rect{0, 0, 0, 5}),
               std::invalid_argument);
}

TEST(CellularAutomata, NoiseDistributionZeroGivesNoWalls) {
  // Arrange
  srand(1);
  // Act
  CellularAutomata ca(5, 0.f, Rect{0, 0, 200, 200});
  // Assert
  EXPECT_EQ(wallFraction(ca.currentGen()), 0.0);
}

TEST(CellularAutomata, NoiseDistributionOneGivesOnlyWalls) {
  // Arrange
  srand(1);
  // Act
  CellularAutomata ca(5, 1.f, Rect{0, 0, 200, 200});
  // Assert
  EXPECT_EQ(wallFraction(ca.currentGen()), 1.0);
}

TEST(CellularAutomata, NoiseDistributionIsTheWallFraction) {
  // Arrange
  srand(1);
  // Act
  CellularAutomata ca(5, .35f, Rect{0, 0, 200, 200});
  // Assert: about 35% of the 40000 cells are walls
  EXPECT_NEAR(wallFraction(ca.currentGen()), .35, .008);
}
