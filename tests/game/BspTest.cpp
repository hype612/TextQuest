// MI-használat: ez a fájl Claude Code segítségével készült.
// A hallgató felülvizsgálta és átdolgozta; sorszintű elkülönítés nem lehetséges. Lásd: szakdolgozat 3.13.
// Unit tests for BspNode: the BSP partition of the map area. The partition
// draws from the global rand(), so every test seeds it with srand(seed) and
// reports the seed on failure through SCOPED_TRACE.
#include "GameSpecific/MapGen/bsp_node.hpp"
#include <cstdlib>
#include <gtest/gtest.h>
#include <vector>

namespace {

// The parameters SceneBuilder::build passes to MapGenerator.
constexpr part_params params{.3f, .7f, 10, 10, 20, 20};
constexpr Rect area{0, 0, 50, 50};
constexpr int seedCount = 100;

void collectLeaves(const BspNode &node, std::vector<Rect> &leaves) {
  if (node.is_leaf()) {
    leaves.push_back(node.rect());
    return;
  }
  collectLeaves(*node.left(), leaves);
  collectLeaves(*node.right(), leaves);
}

// Every child must lie inside its parent; returns false on the first miss.
bool childrenInsideParents(const BspNode &node) {
  if (node.is_leaf())
    return true;
  return node.rect().contains(node.left()->rect()) &&
         node.rect().contains(node.right()->rect()) &&
         childrenInsideParents(*node.left()) &&
         childrenInsideParents(*node.right());
}

// Rect::overlaps counts touching edges as overlapping (intended), so the
// partition check needs its own test for overlap of the interiors.
bool interiorsOverlap(const Rect &a, const Rect &b) {
  return a.x < b.x + static_cast<int>(b.width) &&
         b.x < a.x + static_cast<int>(a.width) &&
         a.y < b.y + static_cast<int>(b.height) &&
         b.y < a.y + static_cast<int>(a.height);
}

} // namespace

TEST(BspNode, EveryChildLiesInsideItsParent) {
  for (int seed = 0; seed < seedCount; ++seed) {
    SCOPED_TRACE(seed);
    // Arrange
    srand(seed);
    // Act
    BspNode root(area, nullptr, params);
    // Assert
    EXPECT_TRUE(childrenInsideParents(root));
  }
}

TEST(BspNode, LeafAreasAddUpToTheParentArea) {
  for (int seed = 0; seed < seedCount; ++seed) {
    SCOPED_TRACE(seed);
    // Arrange
    srand(seed);
    BspNode root(area, nullptr, params);
    // Act
    std::vector<Rect> leaves;
    collectLeaves(root, leaves);
    unsigned long total = 0;
    for (const Rect &r : leaves)
      total += static_cast<unsigned long>(r.width) * r.height;
    // Assert
    EXPECT_EQ(total, static_cast<unsigned long>(area.width) * area.height);
  }
}

TEST(BspNode, LeavesDoNotOverlap) {
  for (int seed = 0; seed < seedCount; ++seed) {
    SCOPED_TRACE(seed);
    // Arrange
    srand(seed);
    BspNode root(area, nullptr, params);
    std::vector<Rect> leaves;
    collectLeaves(root, leaves);
    // Act + Assert
    for (size_t i = 0; i < leaves.size(); ++i)
      for (size_t j = i + 1; j < leaves.size(); ++j)
        EXPECT_FALSE(interiorsOverlap(leaves[i], leaves[j]))
            << "leaves " << i << " and " << j;
  }
}

TEST(BspNode, LeavesRespectTheMinimumSize) {
  for (int seed = 0; seed < seedCount; ++seed) {
    SCOPED_TRACE(seed);
    // Arrange
    srand(seed);
    BspNode root(area, nullptr, params);
    // Act
    std::vector<Rect> leaves;
    collectLeaves(root, leaves);
    // Assert
    for (const Rect &r : leaves) {
      EXPECT_GE(r.width, static_cast<unsigned>(params.min_width));
      EXPECT_GE(r.height, static_cast<unsigned>(params.min_height));
    }
  }
}

TEST(BspNode, AreaWithinMaxSizeIsNotSplit) {
  // Arrange: 20x20 is not larger than max_width/max_height
  srand(0);
  // Act
  BspNode root(Rect{0, 0, 20, 20}, nullptr, params);
  // Assert
  EXPECT_TRUE(root.is_leaf());
}
