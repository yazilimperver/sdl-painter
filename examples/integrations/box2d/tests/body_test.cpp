#include "body.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <gtest/gtest.h>
#include <numbers>
#include <optional>
#include <span>
#include <type_traits>

namespace sp_box2d {
namespace {

// Tutamak küçük bir değer tipi: kopyalanır, değerle geçirilir.
static_assert(std::is_trivially_copyable_v<Body>);

TEST(Body, DefaultHandleIsNull) {
  const Body body;
  EXPECT_FALSE(body.IsValid());
  EXPECT_TRUE(B2_IS_NULL(body.Id()));
}

TEST(Body, CreateBoxUsesSpec) {
  World world;
  const Body box = CreateBox(world, {.position = {2.0F, 3.0F},
                                     .angle = 0.5F,
                                     .half_width = 1.0F,
                                     .half_height = 0.5F,
                                     .material = {.density = 2.0F}});
  ASSERT_TRUE(box.IsValid());
  EXPECT_EQ(b2Body_GetType(box.Id()), b2_dynamicBody);
  EXPECT_FLOAT_EQ(box.Position().x, 2.0F);
  EXPECT_FLOAT_EQ(box.Position().y, 3.0F);
  // b2MakeRot ve b2Rot_GetAngle determinizm için yaklaşık hesaplar
  // (Bhaskara sinüs yaklaşığı + elle yazılmış atan2): 0.5 -> ~0.50065.
  EXPECT_NEAR(box.Angle(), 0.5F, 2e-3F);
  // 2 m x 1 m x 2 kg/m^2 = 4 kg
  EXPECT_NEAR(b2Body_GetMass(box.Id()), 4.0F, 1e-4F);
}

TEST(Body, CreateBoxAppliesMaterial) {
  World world;
  const Body box =
      CreateBox(world, {.material = {.friction = 0.25F, .restitution = 0.75F}});
  b2ShapeId shape{};
  ASSERT_EQ(b2Body_GetShapes(box.Id(), &shape, 1), 1);
  EXPECT_FLOAT_EQ(b2Shape_GetFriction(shape), 0.25F);
  EXPECT_FLOAT_EQ(b2Shape_GetRestitution(shape), 0.75F);
}

TEST(Body, CreateCircleUsesSpec) {
  World world;
  const Body ball =
      CreateCircle(world, {.position = {1.0F, 1.0F}, .radius = 0.5F});
  ASSERT_TRUE(ball.IsValid());
  // pi * 0.5^2 * 1 kg/m^2
  EXPECT_NEAR(b2Body_GetMass(ball.Id()), std::numbers::pi_v<float> * 0.25F,
              1e-4F);
}

TEST(Body, StaticSpecCreatesStaticBody) {
  World world;
  const Body ground = CreateBox(world, {.type = b2_staticBody});
  EXPECT_EQ(b2Body_GetType(ground.Id()), b2_staticBody);
}

TEST(Body, DestroyInvalidatesAndNullsHandle) {
  World world;
  Body box = CreateBox(world, {});
  const Body copy = box;  // aynı gövdeyi gösteren ikinci tutamak
  box.Destroy();
  EXPECT_TRUE(B2_IS_NULL(box.Id()));
  EXPECT_FALSE(copy.IsValid());  // kimlik null değil ama eskidi
  EXPECT_FALSE(B2_IS_NULL(copy.Id()));
}

TEST(Body, DestroyOnNullHandleIsSafe) {
  Body body;
  body.Destroy();
  EXPECT_FALSE(body.IsValid());
}

TEST(Body, HandleBecomesInvalidWhenWorldDies) {
  Body box;
  {
    World world;
    box = CreateBox(world, {});
    ASSERT_TRUE(box.IsValid());
  }
  EXPECT_FALSE(box.IsValid());
}

TEST(Body, EqualityComparesIds) {
  World world;
  const Body a = CreateBox(world, {});
  const Body b = CreateBox(world, {.position = {3.0F, 0.0F}});
  const Body a_again{a.Id()};
  EXPECT_EQ(a, a_again);
  EXPECT_NE(a, b);  // operator!= C++20'de operator=='dan türetilir
}

// Gövdenin tek şeklini döndürür (bu dosyadaki gövdelerin hepsi tek şekilli).
b2ShapeId OnlyShape(Body body) {
  b2ShapeId shape = b2_nullShapeId;
  EXPECT_EQ(b2Body_GetShapes(body.Id(), &shape, 1), 1);
  return shape;
}

TEST(Body, RoundedBoxStoresRadius) {
  World world;
  const Body box = CreateBox(
      world, {.half_width = 0.4F, .half_height = 0.3F, .rounding = 0.1F});
  EXPECT_FLOAT_EQ(b2Shape_GetPolygon(OnlyShape(box)).radius, 0.1F);
}

TEST(Body, CreateCapsuleUsesSpec) {
  World world;
  const Body body = CreateCapsule(
      world, {.position = {1.0F, 2.0F}, .half_length = 0.75F, .radius = 0.2F});
  const b2ShapeId shape = OnlyShape(body);
  ASSERT_EQ(b2Shape_GetType(shape), b2_capsuleShape);
  const b2Capsule capsule = b2Shape_GetCapsule(shape);
  EXPECT_FLOAT_EQ(capsule.center1.x, -0.75F);
  EXPECT_FLOAT_EQ(capsule.center2.x, 0.75F);
  EXPECT_FLOAT_EQ(capsule.radius, 0.2F);
}

TEST(Body, MakeConvexPolygonDropsInteriorPoints) {
  // Kare ve ortasında bir nokta: zarf karedir.
  const std::array<b2Vec2, 5> points{{{-1.0F, -1.0F},
                                      {1.0F, -1.0F},
                                      {0.0F, 0.0F},
                                      {1.0F, 1.0F},
                                      {-1.0F, 1.0F}}};
  const std::optional<b2Polygon> polygon = MakeConvexPolygon(points);
  ASSERT_TRUE(polygon.has_value());
  EXPECT_EQ(polygon->count, 4);
  EXPECT_FLOAT_EQ(polygon->radius, 0.0F);
}

TEST(Body, MakeConvexPolygonRejectsDegenerateInput) {
  const std::array<b2Vec2, 3> collinear{
      {{0.0F, 0.0F}, {1.0F, 0.0F}, {2.0F, 0.0F}}};
  const std::array<b2Vec2, 2> two{{{0.0F, 0.0F}, {1.0F, 1.0F}}};
  EXPECT_FALSE(MakeConvexPolygon(collinear).has_value());
  EXPECT_FALSE(MakeConvexPolygon(two).has_value());
}

TEST(Body, MakeConvexPolygonAcceptsAtMostEightPoints) {
  std::array<b2Vec2, 9> points{};
  for (std::size_t i = 0; i < points.size(); ++i) {
    const float a = 2.0F * std::numbers::pi_v<float> * static_cast<float>(i) /
                    static_cast<float>(points.size());
    points[i] = {std::cos(a), std::sin(a)};
  }
  EXPECT_FALSE(MakeConvexPolygon(points).has_value());
  EXPECT_TRUE(MakeConvexPolygon(std::span(points).first(8)).has_value());
}

TEST(Body, CreatePolygonUsesSpec) {
  World world;
  const std::array<b2Vec2, 3> triangle{
      {{-0.5F, 0.0F}, {0.5F, 0.0F}, {0.0F, 0.8F}}};
  const std::optional<b2Polygon> polygon = MakeConvexPolygon(triangle, 0.05F);
  ASSERT_TRUE(polygon.has_value());

  const Body body =
      CreatePolygon(world, {.position = {0.0F, 3.0F}, .polygon = *polygon});

  const b2ShapeId shape = OnlyShape(body);
  ASSERT_EQ(b2Shape_GetType(shape), b2_polygonShape);
  EXPECT_EQ(b2Shape_GetPolygon(shape).count, 3);
  EXPECT_FLOAT_EQ(b2Shape_GetPolygon(shape).radius, 0.05F);
  EXPECT_FLOAT_EQ(body.Position().y, 3.0F);
}

TEST(Body, CreateSegmentIsStatic) {
  World world;
  const Body body =
      CreateSegment(world, {.point1 = {-1.0F, 0.0F}, .point2 = {1.0F, 1.0F}});
  EXPECT_EQ(b2Body_GetType(body.Id()), b2_staticBody);
  EXPECT_EQ(b2Shape_GetType(OnlyShape(body)), b2_segmentShape);
}

TEST(Body, ChainLoopHasOneSegmentPerPoint) {
  World world;
  const std::array<b2Vec2, 4> square{
      {{-5.0F, 0.0F}, {5.0F, 0.0F}, {5.0F, 5.0F}, {-5.0F, 5.0F}}};
  const Body chain = CreateChain(world, {.points = square});
  EXPECT_EQ(b2Body_GetType(chain.Id()), b2_staticBody);
  EXPECT_EQ(b2Body_GetShapeCount(chain.Id()), 4);
}

TEST(Body, CreateChainRejectsTooFewPoints) {
  World world;
  const std::array<b2Vec2, 3> triangle{
      {{0.0F, 0.0F}, {1.0F, 0.0F}, {0.0F, 1.0F}}};
  EXPECT_FALSE(CreateChain(world, {.points = triangle}).IsValid());
  EXPECT_EQ(b2World_GetCounters(world.Id()).bodyCount, 0);
}

// Zincir tek yüzlü: saat yönünün tersine kapalı zincirde yüz dışarı bakar,
// üstüne bırakılan top üstte kalır. Saat yönünde yüz içe bakar: top üst
// kenardan geçip içeride, alt kenarın üstünde durur.
TEST(Body, ChainWindingDecidesTheSolidSide) {
  constexpr float kStep = 1.0F / 60.0F;
  const std::array<b2Vec2, 4> counter_clockwise{
      {{-10.0F, 0.0F}, {10.0F, 0.0F}, {10.0F, 2.0F}, {-10.0F, 2.0F}}};
  const std::array<b2Vec2, 4> clockwise{
      {{-10.0F, 2.0F}, {10.0F, 2.0F}, {10.0F, 0.0F}, {-10.0F, 0.0F}}};

  World outside;
  CreateChain(outside, {.points = counter_clockwise});
  const Body on_top = CreateCircle(outside, {.position = {0.0F, 5.0F}});
  World inside;
  CreateChain(inside, {.points = clockwise});
  const Body caught = CreateCircle(inside, {.position = {0.0F, 5.0F}});
  for (int i = 0; i < 180; ++i) {
    outside.Step(kStep);
    inside.Step(kStep);
  }

  EXPECT_NEAR(on_top.Position().y, 2.5F, 0.05F);  // Üst kenar + yarıçap.
  EXPECT_NEAR(caught.Position().y, 0.5F, 0.05F);  // Alt kenar + yarıçap.
}

}  // namespace
}  // namespace sp_box2d
