#include "interpolation.h"

#include <box2d/box2d.h>
#include <cmath>
#include <gtest/gtest.h>
#include <numbers>

namespace {

constexpr float kPi = std::numbers::pi_v<float>;

b2Transform MakeTransform(float x, float y, float angle) {
  return {b2Vec2{x, y}, b2MakeRot(angle)};
}

TEST(InterpolationTest, EndpointsReturnTheTwoStates) {
  const b2Transform previous = MakeTransform(1.0F, 2.0F, 0.25F);
  const b2Transform current = MakeTransform(3.0F, -2.0F, 0.75F);

  const b2Transform at_zero = sp_box2d::Interpolate(previous, current, 0.0F);
  const b2Transform at_one = sp_box2d::Interpolate(previous, current, 1.0F);

  EXPECT_FLOAT_EQ(at_zero.p.x, 1.0F);
  EXPECT_FLOAT_EQ(at_zero.p.y, 2.0F);
  EXPECT_NEAR(b2Rot_GetAngle(at_zero.q), b2Rot_GetAngle(previous.q), 1e-6F);
  EXPECT_FLOAT_EQ(at_one.p.x, 3.0F);
  EXPECT_FLOAT_EQ(at_one.p.y, -2.0F);
  EXPECT_NEAR(b2Rot_GetAngle(at_one.q), b2Rot_GetAngle(current.q), 1e-6F);
}

TEST(InterpolationTest, HalfwayIsTheMidpoint) {
  const b2Transform previous = MakeTransform(0.0F, 0.0F, 0.0F);
  const b2Transform current = MakeTransform(2.0F, 4.0F, 0.5F * kPi);

  const b2Transform middle = sp_box2d::Interpolate(previous, current, 0.5F);

  EXPECT_FLOAT_EQ(middle.p.x, 1.0F);
  EXPECT_FLOAT_EQ(middle.p.y, 2.0F);
  // b2MakeRot ve b2Rot_GetAngle yaklaşık (bkz. body_test); tolerans buna göre.
  EXPECT_NEAR(b2Rot_GetAngle(middle.q), 0.25F * kPi, 2e-3F);
}

TEST(InterpolationTest, RotationStaysNormalized) {
  const b2Transform previous = MakeTransform(0.0F, 0.0F, 0.1F);
  const b2Transform current = MakeTransform(0.0F, 0.0F, 2.9F);

  for (const float alpha : {0.1F, 0.3F, 0.5F, 0.7F, 0.9F}) {
    const b2Rot q = sp_box2d::Interpolate(previous, current, alpha).q;
    EXPECT_NEAR(q.c * q.c + q.s * q.s, 1.0F, 1e-5F) << "alpha=" << alpha;
  }
}

// Açılar sayı olarak karıştırılsaydı 170 dereceden -170 dereceye giderken
// yol 0'dan geçerdi (340 derecelik tur). (cos, sin) karışımı kısa yoldan,
// 180 dereceden geçer.
TEST(InterpolationTest, RotationTakesTheShortWayAcrossPi) {
  const float from = 170.0F * kPi / 180.0F;
  const b2Transform previous = MakeTransform(0.0F, 0.0F, from);
  const b2Transform current = MakeTransform(0.0F, 0.0F, -from);

  const float middle =
      b2Rot_GetAngle(sp_box2d::Interpolate(previous, current, 0.5F).q);

  EXPECT_NEAR(std::abs(middle), kPi, 2e-3F);
}

}  // namespace
