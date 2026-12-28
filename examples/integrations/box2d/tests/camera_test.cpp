#include "camera.h"

#include <box2d/box2d.h>
#include <cmath>
#include <gtest/gtest.h>
#include <initializer_list>
#include <numbers>

namespace sp_box2d {
namespace {

// constexpr dönüşümler derleme anında: merkez ekranın ortasına, 1 m sağ ve
// 1 m yukarı 50 piksel sağa ve 50 piksel yukarıya (y aşağı) düşer.
constexpr Camera kCamera{{0.0F, 0.0F}, 50.0F, 800.0F, 600.0F};
static_assert(kCamera.WorldToScreen({0.0F, 0.0F}).x == 400.0F);
static_assert(kCamera.WorldToScreen({0.0F, 0.0F}).y == 300.0F);
static_assert(kCamera.WorldToScreen({1.0F, 1.0F}).x == 450.0F);
static_assert(kCamera.WorldToScreen({1.0F, 1.0F}).y == 250.0F);
static_assert(kCamera.ToPixels(0.5F) == 25.0F);
static_assert(Camera::ToScreenDegrees(0.0F) == 0.0F);
static_assert(Camera::ToScreenDegrees(1.0F) < 0.0F);

TEST(Camera, RoundTripsPoints) {
  const Camera camera{{3.0F, -2.0F}, 37.5F, 1280.0F, 720.0F};
  for (const b2Vec2 p : {b2Vec2{0.0F, 0.0F}, b2Vec2{3.0F, -2.0F},
                         b2Vec2{-12.5F, 7.25F}, b2Vec2{100.0F, -40.0F}}) {
    const b2Vec2 back = camera.ScreenToWorld(camera.WorldToScreen(p));
    EXPECT_NEAR(back.x, p.x, 1e-4F);
    EXPECT_NEAR(back.y, p.y, 1e-4F);
  }
}

TEST(Camera, CenterMapsToViewportCenter) {
  const Camera camera{{5.0F, 8.0F}, 20.0F, 1000.0F, 500.0F};
  const sdl_painter::Point s = camera.WorldToScreen({5.0F, 8.0F});
  EXPECT_FLOAT_EQ(s.x, 500.0F);
  EXPECT_FLOAT_EQ(s.y, 250.0F);
}

TEST(Camera, WorldUpIsScreenUp) {
  const Camera camera;
  const float low = camera.WorldToScreen({0.0F, 0.0F}).y;
  const float high = camera.WorldToScreen({0.0F, 1.0F}).y;
  EXPECT_LT(high, low);  // dünyada yukarı = ekranda küçük y
}

TEST(Camera, ConstructorClampsZoom) {
  EXPECT_FLOAT_EQ(Camera({}, 0.1F, 800.0F, 600.0F).PixelsPerMeter(),
                  Camera::kMinPixelsPerMeter);
  EXPECT_FLOAT_EQ(Camera({}, 1e6F, 800.0F, 600.0F).PixelsPerMeter(),
                  Camera::kMaxPixelsPerMeter);
}

TEST(Camera, SetViewportMovesScreenCenter) {
  Camera camera{{0.0F, 0.0F}, 50.0F, 800.0F, 600.0F};
  camera.SetViewport(1920.0F, 1080.0F);
  const sdl_painter::Point s = camera.WorldToScreen({0.0F, 0.0F});
  EXPECT_FLOAT_EQ(s.x, 960.0F);
  EXPECT_FLOAT_EQ(s.y, 540.0F);
}

TEST(Camera, PanMovesWorldWithCursor) {
  Camera camera{{0.0F, 0.0F}, 40.0F, 800.0F, 600.0F};
  const sdl_painter::Point cursor{200.0F, 150.0F};
  const b2Vec2 grabbed = camera.ScreenToWorld(cursor);
  camera.Pan(30.0F, -20.0F);  // fare 30 piksel sağa, 20 piksel yukarı
  const sdl_painter::Point moved = camera.WorldToScreen(grabbed);
  EXPECT_NEAR(moved.x, cursor.x + 30.0F, 1e-3F);
  EXPECT_NEAR(moved.y, cursor.y - 20.0F, 1e-3F);
}

TEST(Camera, ZoomAtKeepsAnchorFixed) {
  Camera camera{{2.0F, 3.0F}, 50.0F, 800.0F, 600.0F};
  const sdl_painter::Point anchor{620.0F, 110.0F};
  const b2Vec2 before = camera.ScreenToWorld(anchor);
  camera.ZoomAt(anchor, 1.5F);
  EXPECT_FLOAT_EQ(camera.PixelsPerMeter(), 75.0F);
  const b2Vec2 after = camera.ScreenToWorld(anchor);
  EXPECT_NEAR(after.x, before.x, 1e-4F);
  EXPECT_NEAR(after.y, before.y, 1e-4F);
}

TEST(Camera, ZoomAtClampsAndStillKeepsAnchor) {
  Camera camera{{0.0F, 0.0F}, 400.0F, 800.0F, 600.0F};
  const sdl_painter::Point anchor{100.0F, 500.0F};
  const b2Vec2 before = camera.ScreenToWorld(anchor);
  camera.ZoomAt(anchor, 10.0F);
  EXPECT_FLOAT_EQ(camera.PixelsPerMeter(), Camera::kMaxPixelsPerMeter);
  const b2Vec2 after = camera.ScreenToWorld(anchor);
  EXPECT_NEAR(after.x, before.x, 1e-4F);
  EXPECT_NEAR(after.y, before.y, 1e-4F);
}

// Painter::Rotate(derece) noktayı (c*x - s*y, s*x + c*y) ile döndürür, y
// aşağı. Gövde köşesi iki yoldan aynı ekran noktasına düşmeli:
//   A: Box2D'de dünyaya dönüştür, sonra kameradan geçir.
//   B: Painter gibi: merkeze Translate, ToScreenDegrees ile Rotate, yerel
//      köşeyi piksel olarak (y çevrilmiş) çiz.
TEST(Camera, ScreenAngleMatchesBox2DTransform) {
  const Camera camera{{1.0F, 2.0F}, 50.0F, 800.0F, 600.0F};
  const b2Transform xf{{3.0F, 4.0F}, b2MakeRot(0.7F)};
  const b2Vec2 local_corner{0.5F, 0.25F};

  const sdl_painter::Point a =
      camera.WorldToScreen(b2TransformPoint(xf, local_corner));

  const sdl_painter::Point center = camera.WorldToScreen(xf.p);
  const float radians = Camera::ToScreenDegrees(b2Rot_GetAngle(xf.q)) *
                        (std::numbers::pi_v<float> / 180.0F);
  const float c = std::cos(radians);
  const float s = std::sin(radians);
  const float lx = camera.ToPixels(local_corner.x);
  const float ly = -camera.ToPixels(local_corner.y);
  const sdl_painter::Point b{center.x + (c * lx) - (s * ly),
                             center.y + (s * lx) + (c * ly)};

  EXPECT_NEAR(a.x, b.x, 1e-2F);
  EXPECT_NEAR(a.y, b.y, 1e-2F);
}

}  // namespace
}  // namespace sp_box2d
