// MI-használat: ez a fájl Claude Code segítségével készült.
// A hallgató felülvizsgálta és átdolgozta; sorszintű elkülönítés nem lehetséges. Lásd: szakdolgozat 3.13.
// Unit tests for Camera: degree/radian conversion and the followed Transform.
#include "Camera.h"
#include <cmath>
#include <gtest/gtest.h>
#include <numbers>

TEST(Camera, ConstructorStoresTheFovInRadians) {
  Transform t{{0.f, 0.f}, 0.f};

  Camera cam(t, std::numbers::pi_v<float> / 2.f);

  EXPECT_NEAR(cam.fov(), std::numbers::pi_v<float> / 2.f, 1e-6f);
  EXPECT_NEAR(cam.fovDegrees(), 90.f, 1e-4f);
}

TEST(Camera, SetFovDegreesStoresRadians) {
  Transform t{{0.f, 0.f}, 0.f};
  Camera cam(t, 1.f);

  cam.setFovDegrees(90.f);

  EXPECT_NEAR(cam.fov(), std::numbers::pi_v<float> / 2.f, 1e-6f);
  EXPECT_NEAR(cam.fovDegrees(), 90.f, 1e-4f);
}

TEST(Camera, SetFovRadiansIsReadBackInDegrees) {
  Transform t{{0.f, 0.f}, 0.f};
  Camera cam(t, 1.f);

  cam.setFov(std::numbers::pi_v<float>);

  EXPECT_NEAR(cam.fov(), std::numbers::pi_v<float>, 1e-6f);
  EXPECT_NEAR(cam.fovDegrees(), 180.f, 1e-4f);
}

TEST(Camera, FollowsTheTransformItWasGiven) {
  Transform t{{1.f, 2.f}, 0.5f};
  Camera cam(t, 1.f);

  t.position.x = 7.f; // the camera sees later changes, it holds a reference

  EXPECT_EQ(&cam.follow(), &t);
  EXPECT_FLOAT_EQ(cam.follow().position.x, 7.f);
}

TEST(Camera, SetFollowSwitchesToAnotherTransform) {
  Transform a{{1.f, 1.f}, 0.f}, b{{5.f, 5.f}, 1.f};
  Camera cam(a, 1.f);

  cam.setFollow(b);

  EXPECT_EQ(&cam.follow(), &b);
  EXPECT_EQ(cam.follow().position, (vec2f{5.f, 5.f}));
}
