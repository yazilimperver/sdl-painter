#include "debug_draw.h"

#include <array>
#include <box2d/box2d.h>
#include <gtest/gtest.h>
#include <numbers>
#include <vector>

namespace {

// Renk dönüşümleri constexpr: derleme anında sınanır.
static_assert(sp_box2d::ToColor(b2_colorRed).r == 255);
static_assert(sp_box2d::ToColor(b2_colorRed).g == 0);
static_assert(sp_box2d::ToColor(b2_colorRed).a == 255);
static_assert(sp_box2d::ToColor(static_cast<b2HexColor>(0x123456), 7).g ==
              0x34);
static_assert(sp_box2d::ToColor(static_cast<b2HexColor>(0x123456), 7).a == 7);
static_assert(sp_box2d::FillColor(static_cast<b2HexColor>(0xFF8000)).r == 127);
static_assert(sp_box2d::FillColor(static_cast<b2HexColor>(0xFF8000)).g == 64);
static_assert(sp_box2d::FillColor(static_cast<b2HexColor>(0xFF8000)).a == 255);

TEST(DebugDrawTest, ToColorSplitsChannels) {
  const sdl_painter::Color color =
      sp_box2d::ToColor(static_cast<b2HexColor>(0xA1B2C3));
  EXPECT_EQ(color.r, 0xA1);
  EXPECT_EQ(color.g, 0xB2);
  EXPECT_EQ(color.b, 0xC3);
  EXPECT_EQ(color.a, 255);
}

// Yerel kare, gövde (1, 2)'de ve 90 derece dönmüş: köşe (0.5, 0.5) dünyada
// (0.5, 2.5)'e düşer. Kamera merkezi (0, 0), 50 piksel/metre, 800 x 600.
TEST(DebugDrawTest, ToScreenAppliesBodyTransformThenCamera) {
  const std::array<b2Vec2, 4> square{
      {{-0.5F, -0.5F}, {0.5F, -0.5F}, {0.5F, 0.5F}, {-0.5F, 0.5F}}};
  const b2Transform transform{{1.0F, 2.0F},
                              b2MakeRot(0.5F * std::numbers::pi_v<float>)};
  const sp_box2d::Camera camera{{0.0F, 0.0F}, 50.0F, 800.0F, 600.0F};
  std::vector<sdl_painter::Point> points;

  sp_box2d::ToScreen(square, transform, camera, points);

  ASSERT_EQ(points.size(), 4U);
  // Dünya (0.5, 2.5) → ekran (400 + 25, 300 - 125).
  EXPECT_NEAR(points[2].x, 425.0F, 0.2F);
  EXPECT_NEAR(points[2].y, 175.0F, 0.2F);
  // Dünya (1.5, 1.5) → ekran (475, 225).
  EXPECT_NEAR(points[0].x, 475.0F, 0.2F);
  EXPECT_NEAR(points[0].y, 225.0F, 0.2F);
}

TEST(DebugDrawTest, ToScreenReusesTheBuffer) {
  const std::array<b2Vec2, 3> triangle{
      {{0.0F, 0.0F}, {1.0F, 0.0F}, {0.0F, 1.0F}}};
  const sp_box2d::Camera camera;
  std::vector<sdl_painter::Point> points(10);

  sp_box2d::ToScreen(triangle, b2Transform_identity, camera, points);

  EXPECT_EQ(points.size(), 3U);  // Eski içerik temizlendi.
}

}  // namespace
