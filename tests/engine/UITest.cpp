// MI-használat: ez a fájl Claude Code segítségével készült.
// A hallgató felülvizsgálta és átdolgozta; sorszintű elkülönítés nem lehetséges. Lásd: szakdolgozat 3.13.
// Unit tests for UIElement (dirty flags, timed overrides) and UIManager
// (handles, what process() writes, removal), using FakeRenderer.
#include "FakeRenderer.h"
#include "UIElement.h"
#include "UIManager.h"
#include <algorithm>
#include <gtest/gtest.h>
#include <string>
#include <vector>

namespace {

UIElement makeElement() {
  return UIElement(Rect{2, 2, 10, 3}, Rect{1, 1, 8, 1},
                   std::vector<std::string>{"+--------+", "|        |", "+--------+"});
}

} // namespace

// =============
//  UIElement
// =============

TEST(UIElement, NewElementHasDesignAndContentToWrite) {
  UIElement e = makeElement();

  EXPECT_TRUE(e.takeDesign().has_value());
  EXPECT_TRUE(e.takeContent().has_value());
}

TEST(UIElement, TakeReturnsAValueOnlyOnce) {
  UIElement e = makeElement();
  e.takeDesign();
  e.takeContent();

  EXPECT_FALSE(e.takeDesign().has_value());
  EXPECT_FALSE(e.takeContent().has_value());
}

TEST(UIElement, UpdatesMakeTheElementDirtyAgain) {
  UIElement e = makeElement();
  e.takeDesign();
  e.takeContent();

  e.updateContent({"hi"});
  EXPECT_FALSE(e.takeDesign().has_value());
  ASSERT_TRUE(e.takeContent().has_value());

  e.updateDesign({"new"});
  EXPECT_FALSE(e.takeContent().has_value());
  ASSERT_TRUE(e.takeDesign().has_value());
}

TEST(UIElement, ColorOverrideLastsUntilTickUsesUpTheTime) {
  UIElement e = makeElement();
  e.setFgColor(0x111111);
  e.setColorForSec(0xff0000, 0x00ff00, 1.f);

  EXPECT_EQ(e.fgColor(), 0xff0000u);
  EXPECT_EQ(e.bgColor(), 0x00ff00u);

  e.tick(0.5f);
  EXPECT_EQ(e.fgColor(), 0xff0000u);

  e.tick(0.6f);
  EXPECT_EQ(e.fgColor(), 0x111111u); // back to the base color
  EXPECT_FALSE(e.bgColor().has_value());
}

TEST(UIElement, ContentOverrideLastsUntilTickUsesUpTheTime) {
  UIElement e = makeElement();
  e.updateContent({"base"});
  e.setContentForSec({"flash"}, 1.f);

  EXPECT_EQ(e.peekContent(), (std::vector<std::string>{"flash"}));

  e.tick(0.5f);
  EXPECT_EQ(e.peekContent(), (std::vector<std::string>{"flash"}));

  e.tick(0.6f);
  EXPECT_EQ(e.peekContent(), (std::vector<std::string>{"base"}));
}

TEST(UIElement, ExpiringOverrideMakesTheElementDirtyAgain) {
  UIElement e = makeElement();
  e.setColorForSec(0xff0000, std::nullopt, 1.f);
  e.setContentForSec({"flash"}, 1.f);
  e.takeDesign();
  e.takeContent();

  e.tick(1.5f);

  EXPECT_TRUE(e.takeDesign().has_value());
  ASSERT_TRUE(e.takeContent().has_value());
}

// =============
//  UIManager
// =============

TEST(UIManager, AddElementReturnsTheOverlayId) {
  FakeRenderer renderer;
  UIManager ui(renderer);

  UIElementHandle a = ui.addElement(makeElement());
  UIElementHandle b = ui.addElement(makeElement());

  EXPECT_EQ(a, renderer.creates[0].result);
  EXPECT_EQ(b, renderer.creates[1].result);
  EXPECT_NE(a, b);
  EXPECT_NE(ui.elementAt(a), nullptr);
}

TEST(UIManager, AddElementReturnsMinusOneWhenTheRendererRejectsIt) {
  FakeRenderer renderer;
  UIManager ui(renderer);
  renderer.rejectNext = true;

  UIElementHandle h = ui.addElement(makeElement());

  EXPECT_EQ(h, -1);
  EXPECT_EQ(ui.elementAt(h), nullptr);
}

TEST(UIManager, FirstProcessWritesDesignAndContent) {
  FakeRenderer renderer;
  UIManager ui(renderer);
  UIElementHandle h = ui.addElement(makeElement());
  ui.elementAt(h)->updateContent({"hello"});

  ui.process(0.016f);

  ASSERT_EQ(renderer.sets.size(), 1u);
  ASSERT_EQ(renderer.regions.size(), 1u);
  EXPECT_EQ(renderer.sets[0].id, h);
  EXPECT_EQ(renderer.regions[0].id, h);
  EXPECT_EQ(renderer.regions[0].content, (std::vector<std::string>{"hello"}));
}

TEST(UIManager, ProcessWithoutChangesWritesNothing) {
  FakeRenderer renderer;
  UIManager ui(renderer);
  ui.addElement(makeElement());
  ui.process(0.016f);

  ui.process(0.016f);

  EXPECT_EQ(renderer.sets.size(), 1u);
  EXPECT_EQ(renderer.regions.size(), 1u);
}

TEST(UIManager, ContentOnlyChangeWritesOnlyTheRegion) {
  FakeRenderer renderer;
  UIManager ui(renderer);
  UIElementHandle h = ui.addElement(makeElement());
  ui.process(0.016f);

  ui.elementAt(h)->updateContent({"changed"});
  ui.process(0.016f);

  EXPECT_EQ(renderer.sets.size(), 1u);
  ASSERT_EQ(renderer.regions.size(), 2u);
  EXPECT_EQ(renderer.regions[1].content, (std::vector<std::string>{"changed"}));
}

TEST(UIManager, RemoveElementDestroysTheOverlayAndInvalidatesTheHandle) {
  FakeRenderer renderer;
  UIManager ui(renderer);
  UIElementHandle h = ui.addElement(makeElement());

  ui.removeElement(h);

  EXPECT_EQ(renderer.destroyed, (std::vector<OverlayId>{h}));
  EXPECT_EQ(ui.elementAt(h), nullptr);
}

TEST(UIManager, ClearDestroysEveryOverlay) {
  FakeRenderer renderer;
  UIManager ui(renderer);
  UIElementHandle a = ui.addElement(makeElement());
  UIElementHandle b = ui.addElement(makeElement());

  ui.clear();

  EXPECT_EQ(renderer.destroyed.size(), 2u);
  EXPECT_NE(std::find(renderer.destroyed.begin(), renderer.destroyed.end(), a),
            renderer.destroyed.end());
  EXPECT_NE(std::find(renderer.destroyed.begin(), renderer.destroyed.end(), b),
            renderer.destroyed.end());
  EXPECT_EQ(ui.elementAt(a), nullptr);
  EXPECT_EQ(ui.elementAt(b), nullptr);
}

TEST(UIManager, SetVisibleForwardsToTheRenderer) {
  FakeRenderer renderer;
  UIManager ui(renderer);
  UIElementHandle h = ui.addElement(makeElement());

  ui.setVisible(h, false);
  ui.setVisible(h, true);

  ASSERT_EQ(renderer.visibility.size(), 2u);
  EXPECT_EQ(renderer.visibility[0].id, h);
  EXPECT_FALSE(renderer.visibility[0].visible);
  EXPECT_TRUE(renderer.visibility[1].visible);
}

TEST(UIManager, SetVisibleIgnoresUnknownHandles) {
  FakeRenderer renderer;
  UIManager ui(renderer);

  ui.setVisible(42, false);

  EXPECT_TRUE(renderer.visibility.empty());
}

TEST(UIManager, HiddenElementStillAcceptsUpdates) {
  FakeRenderer renderer;
  UIManager ui(renderer);
  UIElementHandle h = ui.addElement(makeElement());
  ui.process(0.016f);
  ui.setVisible(h, false);

  ui.elementAt(h)->updateContent({"while hidden"});
  ui.process(0.016f);

  ASSERT_EQ(renderer.regions.size(), 2u);
  EXPECT_EQ(renderer.regions[1].content,
            std::vector<std::string>{"while hidden"});
}
