// MI-használat: ez a fájl Claude Code segítségével készült.
// A hallgató felülvizsgálta és átdolgozta; sorszintű elkülönítés nem lehetséges. Lásd: szakdolgozat 3.13.
// Unit tests for TextureMapper: parsing, nearest-neighbour scaling and
// column sampling. Textures are rows joined with '\n'; width = index of the
// first '\n'.
#include "TestHelpers.h"
#include "TextureMapper.h"
#include <gtest/gtest.h>
#include <string>
#include <vector>

namespace {

// 4x2 texture whose columns are '0','1','2','3' (same in both rows).
const std::string columns = "0123\n0123\n";

}

TEST(TextureMapper, ParsesWidthAndHeightFromTheTexture) {
  TextureMapper tm(std::string("ab\ncd\nef\n"));

  // Same-size scaling is the identity only if the dimensions were parsed right
  EXPECT_EQ(tm.scaledTex(2, 3, 0), "ab\ncd\nef\n");
}

TEST(TextureMapper, UpscalingTwoByTwoToFourByFourDuplicatesEachTexel) {
  TextureMapper tm(std::string("ab\ncd\n"));

  EXPECT_EQ(tm.scaledTex(4, 4, 0), "aabb\n"
                                   "aabb\n"
                                   "ccdd\n"
                                   "ccdd\n");
}

TEST(TextureMapper, ScaledOutputHasNewlineAtTheEndOfEveryRow) {
  TextureMapper tm(std::string("ab\ncd\n"));
  std::string out = tm.scaledTex(5, 3, 0);
  ASSERT_EQ(out.size(), 18u);
  EXPECT_EQ(out[5], '\n');
  EXPECT_EQ(out[11], '\n');
  EXPECT_EQ(out[17], '\n');
}

TEST(TextureMapper, ColumnLengthEqualsTheVisibleRange) {
  TextureMapper tm(columns);
  EXPECT_EQ(tm.texColumnAt(10, 0.5f, 0, 10).size(), 10u);
  EXPECT_EQ(tm.texColumnAt(10, 0.5f, 3, 7).size(), 4u);
  EXPECT_EQ(tm.texColumnAt(10, 0.5f, 5, 5).size(), 0u);
}

TEST(TextureMapper, HitpointZeroSamplesTheFirstColumn) {
  TextureMapper tm(columns);
  EXPECT_EQ(tm.texColumnAt(4, 0.f, 0, 4), "0000");
}

TEST(TextureMapper, HitpointJustBelowOneSamplesTheLastColumn) {
  TextureMapper tm(columns);
  EXPECT_EQ(tm.texColumnAt(4, 0.999f, 0, 4), "3333");
}

TEST(TextureMapper, ShadingIndexSelectsTheMatchingVariant) {
  TextureMapper tm(shadingVariants());

  for (int i = 0; i < 8; ++i) {
    SCOPED_TRACE(i);
    EXPECT_EQ(tm.texColumnAt(4, 0.5f, 0, 4, i),
              std::string(4, testShades[i]));
    EXPECT_EQ(tm.scaledTex(2, 2, i)[0], testShades[i]);
  }
}

TEST(TextureMapper, ColumnWithoutShadingIndexUsesTheBrightestVariant) {
  TextureMapper tm(shadingVariants());
  EXPECT_EQ(tm.texColumnAt(4, 0.5f, 0, 4), "0000");
}

TEST(TextureMapper, OutOfRangeShadingIndexIsClampedToExistingVariants) {
  TextureMapper tm(shadingVariants());
  EXPECT_EQ(tm.texColumnAt(4, 0.5f, 0, 4, 99), "7777");
  EXPECT_EQ(tm.texColumnAt(4, 0.5f, 0, 4, -3), "0000");
}
