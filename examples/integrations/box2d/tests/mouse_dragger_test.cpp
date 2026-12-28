#include "mouse_dragger.h"

#include <box2d/box2d.h>
#include <gtest/gtest.h>
#include <optional>
#include <type_traits>

#include "body.h"
#include "world.h"

namespace sp_box2d {
namespace {

static_assert(!std::is_copy_constructible_v<MouseDragger>);
static_assert(!std::is_move_constructible_v<MouseDragger>);

constexpr float kTimeStep = 1.0F / 60.0F;

int BodyCount(const World& world) {
  return b2World_GetCounters(world.Id()).bodyCount;
}

TEST(FindDynamicBodyAt, UsesTheExactShapeAndSkipsStaticBodies) {
  World world;
  const Body ball = CreateCircle(world, {.radius = 1.0F});
  CreateBox(world, {.position = {5.0F, 0.0F}, .type = b2_staticBody});

  EXPECT_EQ(FindDynamicBodyAt(world, {0.5F, 0.5F}), ball);
  // Dairenin AABB'sinin içinde, kendisinin dışında.
  EXPECT_FALSE(FindDynamicBodyAt(world, {0.9F, 0.9F}).has_value());
  EXPECT_FALSE(FindDynamicBodyAt(world, {5.0F, 0.0F}).has_value());
}

TEST(MouseDragger, GrabbingEmptySpaceDoesNothing) {
  World world;
  MouseDragger dragger;
  EXPECT_FALSE(dragger.Grab(world, {0.0F, 0.0F}));
  EXPECT_FALSE(dragger.IsActive());
  EXPECT_EQ(BodyCount(world), 0);
  dragger.MoveTo({1.0F, 1.0F});  // Tutuş yokken güvenli.
  dragger.Release();
}

TEST(MouseDragger, PullsTheBodyToTheTargetAndCleansUp) {
  World world;
  const Body box = CreateBox(world, {});
  {
    MouseDragger dragger;
    ASSERT_TRUE(dragger.Grab(world, {0.0F, 0.0F}));
    EXPECT_EQ(BodyCount(world), 2);  // Kutu ve yardımcı gövde.
    dragger.MoveTo({3.0F, 2.0F});
    for (int i = 0; i < 120; ++i) {
      world.Step(kTimeStep);
    }
    EXPECT_NEAR(box.Position().x, 3.0F, 0.1F);
    EXPECT_NEAR(box.Position().y, 2.0F, 0.1F);
  }  // Yıkıcı bırakır.
  EXPECT_EQ(BodyCount(world), 1);
  EXPECT_EQ(b2World_GetCounters(world.Id()).jointCount, 0);
}

TEST(MouseDragger, SurvivesTheBodyBeingDestroyed) {
  World world;
  Body box = CreateBox(world, {});
  MouseDragger dragger;
  ASSERT_TRUE(dragger.Grab(world, {0.0F, 0.0F}));

  box.Destroy();  // Eklemi de siler.

  EXPECT_FALSE(dragger.IsActive());
  dragger.MoveTo({1.0F, 0.0F});
  dragger.Release();
  EXPECT_EQ(BodyCount(world), 0);  // Yardımcı gövde de silindi.
}

TEST(MouseDragger, SurvivesTheWorldBeingDestroyed) {
  MouseDragger dragger;
  {
    World world;
    CreateBox(world, {});
    ASSERT_TRUE(dragger.Grab(world, {0.0F, 0.0F}));
  }
  EXPECT_FALSE(dragger.IsActive());
  dragger.Release();
}

}  // namespace
}  // namespace sp_box2d
