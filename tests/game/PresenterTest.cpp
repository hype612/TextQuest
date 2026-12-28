// MI-használat: ez a fájl Claude Code segítségével készült.
// A hallgató felülvizsgálta és átdolgozta; sorszintű elkülönítés nem lehetséges. Lásd: szakdolgozat 3.13.
// Unit tests for the HUD presenters and HealthObserverFanOut, using a real
// UIManager on a FakeRenderer. Results are read back from the UIElements.
#include "FakeRenderer.h"
#include "GameSpecific/Headers/BossHealthPresenter.h"
#include "GameSpecific/Headers/DamageFlashPresenter.h"
#include "GameSpecific/Headers/HealthBarPresenter.h"
#include "GameSpecific/Headers/HealthObserverFanOut.h"
#include "GameSpecific/Headers/MinimapPresenter.h"
#include "GameSpecific/Headers/ViewmodelPresenter.h"
#include "RecordingObservers.h"
#include "TestHelpers.h"
#include <algorithm>
#include <gtest/gtest.h>
#include <numbers>
#include <string>
#include <vector>

namespace {

constexpr float pi = std::numbers::pi_v<float>;

class PresenterTest : public ::testing::Test {
protected:
  PresenterTest() : ui(renderer) {}

  UIElementHandle addElement(Rect area, Rect writable,
                             std::vector<std::string> design) {
    return ui.addElement(UIElement(area, writable, std::move(design)));
  }

  const std::vector<std::string> &content(UIElementHandle h) {
    return ui.elementAt(h)->peekContent();
  }

  FakeRenderer renderer;
  UIManager ui;
};

} // namespace

// =============
//  HealthBarPresenter
// =============

class HealthBarTest : public PresenterTest {
protected:
  // Writable area is 48 wide; the label " 100/100" takes 8, leaving 40 for
  // the bar.
  HealthBarTest() {
    Rect area{1, 1, 50, 3};
    handle = addElement(area, Rect{1, 1, 48, 1},
                        HealthBarPresenter::design(area));
  }

  std::string line() { return content(handle).at(0); }
  static int hashes(const std::string &s) {
    return static_cast<int>(std::count(s.begin(), s.end(), '#'));
  }

  UIElementHandle handle;
};

TEST_F(HealthBarTest, FullHealthFillsTheBar) {
  HealthBarPresenter bar(ui, handle, 100);

  bar.onHealthChanged(100);

  EXPECT_EQ(line().size(), 48u);
  EXPECT_EQ(hashes(line()), 40);
  EXPECT_NE(line().find("100/100"), std::string::npos);
}

TEST_F(HealthBarTest, HalfHealthFillsHalfTheBar) {
  HealthBarPresenter bar(ui, handle, 100);

  bar.onHealthChanged(50);

  EXPECT_EQ(line().size(), 48u);
  EXPECT_EQ(hashes(line()), 20);
  EXPECT_NE(line().find("50/100"), std::string::npos);
}

TEST_F(HealthBarTest, ZeroHealthLeavesTheBarEmpty) {
  HealthBarPresenter bar(ui, handle, 100);

  bar.onHealthChanged(0);

  EXPECT_EQ(line().size(), 48u);
  EXPECT_EQ(hashes(line()), 0);
}

TEST_F(HealthBarTest, ValuesOutsideTheRangeAreClamped) {
  HealthBarPresenter bar(ui, handle, 100);

  bar.onHealthChanged(150);
  EXPECT_EQ(line().size(), 48u);
  EXPECT_EQ(hashes(line()), 40);
  EXPECT_NE(line().find("100/100"), std::string::npos);

  bar.onHealthChanged(-20);
  EXPECT_EQ(line().size(), 48u);
  EXPECT_EQ(hashes(line()), 0);
  EXPECT_NE(line().find(" 0/100"), std::string::npos);
}

// =============
//  MinimapPresenter
// =============

class MinimapTest : public PresenterTest {
protected:
  // Window of 7x5 map cells around the player.
  MinimapTest() {
    Rect area{0, 0, 9, 7};
    handle = addElement(area, Rect{1, 1, 7, 5}, MinimapPresenter::design(area));
    loadMap(scene, room(9, 9));
  }

  SceneManager scene;
  UIElementHandle handle;
  Transform player{{4.5f, 4.5f}, 0.f};
};

TEST_F(MinimapTest, ArrowPointsWhereThePlayerFaces) {
  MinimapPresenter map(ui, handle, scene, player);

  const std::vector<std::pair<float, char>> cases = {
      {0.f, '^'}, {pi / 2.f, '>'}, {pi, 'v'}, {3.f * pi / 2.f, '<'}};
  for (auto [angle, arrow] : cases) {
    SCOPED_TRACE(angle);
    player.angle = angle;
    map.update();
    EXPECT_EQ(content(handle).at(2)[3], arrow);
  }
}

TEST_F(MinimapTest, WallsAreDrawnAsHashAndEnemiesAsE) {
  std::string m = room(9, 9).map;
  m[4 * 9 + 5] = '#'; // right of the player
  scene.initializeNewMap(m, 9, 9);
  ControllerScript s;
  EntityOpts dead;
  dead.hp = 0;
  Entity alive = makeEntity({3.5f, 5.5f}, 0.f, s);
  Entity gone = makeEntity({5.5f, 3.5f}, 0.f, s, dead);
  scene.AddEntity(alive);
  scene.AddEntity(gone);
  MinimapPresenter map(ui, handle, scene, player);

  // Higher map y is drawn higher up: row 2 is the player's y
  EXPECT_EQ(content(handle), (std::vector<std::string>{"       ",
                                                       "  e    ",
                                                       "   ^#  ",
                                                       "       ",
                                                       "       "}));
}

TEST_F(MinimapTest, WindowIsClippedAtTheMapEdges) {
  player.position = {1.5f, 1.5f};
  MinimapPresenter map(ui, handle, scene, player);

  // Cells left of x=0 and below y=0 are outside the map and stay blank
  EXPECT_EQ(content(handle), (std::vector<std::string>{"  #    ",
                                                       "  #    ",
                                                       "  #^   ",
                                                       "  #####",
                                                       "       "}));
}

// =============
//  DamageFlashPresenter
// =============

TEST_F(PresenterTest, DamageFlashTintsEveryElementWhenHealthDrops) {
  UIElementHandle a = addElement(Rect{0, 0, 5, 3}, Rect{1, 1, 3, 1}, {});
  UIElementHandle b = addElement(Rect{0, 4, 5, 3}, Rect{1, 1, 3, 1}, {});
  DamageFlashPresenter flash(ui, {a, b}, 100);

  flash.onHealthChanged(70);

  EXPECT_TRUE(ui.elementAt(a)->fgColor().has_value());
  EXPECT_TRUE(ui.elementAt(b)->fgColor().has_value());
}

TEST_F(PresenterTest, DamageFlashEndsAfterAShortTime) {
  UIElementHandle a = addElement(Rect{0, 0, 5, 3}, Rect{1, 1, 3, 1}, {});
  DamageFlashPresenter flash(ui, {a}, 100);
  flash.onHealthChanged(70);

  ui.process(1.f);

  EXPECT_FALSE(ui.elementAt(a)->fgColor().has_value());
}

// Pins down the current behavior: only damage flashes, healing does not.
TEST_F(PresenterTest, DamageFlashDoesNotFlashOnHealingOrUnchangedHealth) {
  UIElementHandle a = addElement(Rect{0, 0, 5, 3}, Rect{1, 1, 3, 1}, {});
  DamageFlashPresenter flash(ui, {a}, 100);

  flash.onHealthChanged(100);
  EXPECT_FALSE(ui.elementAt(a)->fgColor().has_value());

  flash.onHealthChanged(50);
  ui.process(1.f); // let the damage flash run out
  flash.onHealthChanged(80);
  EXPECT_FALSE(ui.elementAt(a)->fgColor().has_value());
}

// =============
//  ViewmodelPresenter
// =============

TEST_F(PresenterTest, ViewmodelKicksAndTintsOnAShot) {
  Rect area = ViewmodelPresenter::area(80, 24);
  UIElementHandle h = ui.addElement(ViewmodelPresenter::makeElement(area));
  ViewmodelPresenter viewmodel(ui, h);
  const std::vector<std::string> idle = content(h);
  const std::optional<uint32_t> idleColor = ui.elementAt(h)->fgColor();

  viewmodel.onShoot();

  EXPECT_NE(content(h), idle);
  EXPECT_NE(ui.elementAt(h)->fgColor(), idleColor);
}

TEST_F(PresenterTest, ViewmodelReturnsToIdleAfterTheAnimation) {
  Rect area = ViewmodelPresenter::area(80, 24);
  UIElementHandle h = ui.addElement(ViewmodelPresenter::makeElement(area));
  ViewmodelPresenter viewmodel(ui, h);
  const std::vector<std::string> idle = content(h);
  viewmodel.onShoot();
  const std::vector<std::string> recoil = content(h);

  viewmodel.update(0.07f); // settle frame
  EXPECT_NE(content(h), recoil);
  EXPECT_NE(content(h), idle);

  viewmodel.update(0.1f);
  EXPECT_EQ(content(h), idle);
}

// =============
//  BossHealthPresenter
// =============

class BossHealthTest : public PresenterTest {
protected:
  BossHealthTest() {
    Rect area{1, 1, 50, 3};
    handle = addElement(area, Rect{1, 1, 48, 1},
                        HealthBarPresenter::design(area));
  }

  bool visible() { return renderer.visibility.back().visible; }

  UIElementHandle handle;
};

TEST_F(BossHealthTest, SightingThePlayerRevealsTheElement) {
  BossHealthPresenter presenter(ui, handle, 500);

  presenter.onStateChanged("CHASE");

  ASSERT_EQ(renderer.visibility.size(), 1u);
  EXPECT_EQ(renderer.visibility[0].id, handle);
  EXPECT_TRUE(visible());
}

TEST_F(BossHealthTest, IdleDoesNotRevealTheElement) {
  BossHealthPresenter presenter(ui, handle, 500);

  presenter.onStateChanged("IDLE");

  EXPECT_TRUE(renderer.visibility.empty());
}

TEST_F(BossHealthTest, DamageRevealsTheElementAndShowsTheHealth) {
  BossHealthPresenter presenter(ui, handle, 500);
  EXPECT_NE(content(handle).at(0).find("500/500"), std::string::npos);

  presenter.onHealthChanged(420);

  EXPECT_NE(content(handle).at(0).find("420/500"), std::string::npos);
  EXPECT_TRUE(visible());
}

TEST_F(BossHealthTest, DeathHidesTheElement) {
  BossHealthPresenter presenter(ui, handle, 500);
  presenter.onStateChanged("ATTACK");

  presenter.onHealthChanged(0);

  EXPECT_FALSE(visible());
}

TEST_F(BossHealthTest, StaysHiddenAfterALaterStateChange) {
  BossHealthPresenter presenter(ui, handle, 500);
  presenter.onHealthChanged(-5);

  presenter.onStateChanged("CHASE");

  EXPECT_FALSE(visible());
}

// =============
//  HealthObserverFanOut
// =============

namespace {
struct OrderObserver : IHealthObserver {
  OrderObserver(std::vector<int> &log, int tag) : log(log), tag(tag) {}
  void onHealthChanged(int) override { log.push_back(tag); }
  std::vector<int> &log;
  int tag;
};
} // namespace

TEST(HealthObserverFanOut, ForwardsEveryEventToEveryObserverInOrder) {
  HealthObserverFanOut fanOut;
  RecordingHealthObserver a, b;
  fanOut.add(&a);
  fanOut.add(&b);

  fanOut.onHealthChanged(80);
  fanOut.onHealthChanged(60);

  EXPECT_EQ(a.values, (std::vector<int>{80, 60}));
  EXPECT_EQ(b.values, (std::vector<int>{80, 60}));
}

TEST(HealthObserverFanOut, CallsObserversInTheOrderTheyWereAdded) {
  std::vector<int> log;
  HealthObserverFanOut fanOut;
  OrderObserver first(log, 1), second(log, 2);
  fanOut.add(&first);
  fanOut.add(&second);

  fanOut.onHealthChanged(10);

  EXPECT_EQ(log, (std::vector<int>{1, 2}));
}
