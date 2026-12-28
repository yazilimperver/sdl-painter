#include "world.h"

#include <gtest/gtest.h>
#include <type_traits>
#include <utility>

#include "body.h"

namespace sp_box2d {
namespace {

// Sahiplik kuralları derleme anında: kopya yok, taşıma var ve istisnasız.
static_assert(!std::is_copy_constructible_v<World>);
static_assert(!std::is_copy_assignable_v<World>);
static_assert(std::is_nothrow_move_constructible_v<World>);
static_assert(std::is_nothrow_move_assignable_v<World>);

constexpr float kTimeStep = 1.0F / 60.0F;

TEST(World, CreatesValidWorld) {
  const World world;
  EXPECT_TRUE(world.IsValid());
  EXPECT_TRUE(b2World_IsValid(world.Id()));
}

TEST(World, AppliesGravitySetting) {
  const World world(WorldSettings{.gravity = {0.0F, -3.0F}});
  const b2Vec2 gravity = b2World_GetGravity(world.Id());
  EXPECT_FLOAT_EQ(gravity.x, 0.0F);
  EXPECT_FLOAT_EQ(gravity.y, -3.0F);
}

TEST(World, DestructorDestroysWorld) {
  b2WorldId id{};
  {
    const World world;
    id = world.Id();
    ASSERT_TRUE(b2World_IsValid(id));
  }
  EXPECT_FALSE(b2World_IsValid(id));
}

TEST(World, MoveConstructionTransfersOwnership) {
  World source;
  const b2WorldId id = source.Id();
  const World target(std::move(source));
  EXPECT_FALSE(source.IsValid());  // NOLINT: taşınan nesneyi bilerek okuyoruz
  EXPECT_TRUE(target.IsValid());
  // B2_ID_EQUALS gövde, şekil ve eklem kimlikleri içindir; b2WorldId'de
  // world0 alanı yok. Dünya kimliği b2StoreWorldId ile sayıya çevrilir.
  EXPECT_EQ(b2StoreWorldId(target.Id()), b2StoreWorldId(id));
}

TEST(World, MoveAssignmentDestroysPreviousWorld) {
  World first;
  World second;
  const b2WorldId old_id = first.Id();
  const b2WorldId new_id = second.Id();
  first = std::move(second);
  EXPECT_FALSE(b2World_IsValid(old_id));
  EXPECT_EQ(b2StoreWorldId(first.Id()), b2StoreWorldId(new_id));
  EXPECT_FALSE(second.IsValid());  // NOLINT: taşınan nesneyi bilerek okuyoruz
}

// Box2D'nin hello world'ü sarmalayıcıyla: kutu zemine oturur.
TEST(World, HelloWorldBoxComesToRest) {
  World world;
  CreateBox(world, {.position = {0.0F, -10.0F},
                    .half_width = 50.0F,
                    .half_height = 10.0F,
                    .type = b2_staticBody});
  const Body box = CreateBox(world, {.position = {0.0F, 4.0F},
                                     .half_width = 1.0F,
                                     .half_height = 1.0F,
                                     .material = {.friction = 0.3F}});
  for (int i = 0; i < 90; ++i) {
    world.Step(kTimeStep);
  }
  EXPECT_NEAR(box.Position().x, 0.0F, 1e-3F);
  EXPECT_NEAR(box.Position().y, 1.0F, 1e-2F);
  EXPECT_NEAR(box.Angle(), 0.0F, 1e-3F);
}

TEST(World, SubStepCountIsUsed) {
  // Aynı sahne farklı alt adım sayısıyla aynı sonuca varmaz; ayar gerçekten
  // b2World_Step'e gidiyor mu, bunu sınar.
  auto simulate = [](int32_t sub_steps) {
    World world(WorldSettings{.sub_step_count = sub_steps});
    CreateBox(world, {.position = {0.0F, -1.0F},
                      .half_width = 5.0F,
                      .half_height = 1.0F,
                      .type = b2_staticBody});
    const Body box = CreateBox(world, {.position = {0.0F, 3.0F}});
    for (int i = 0; i < 40; ++i) {
      world.Step(kTimeStep);
    }
    return box.Position().y;
  };
  EXPECT_NE(simulate(1), simulate(8));
}

}  // namespace
}  // namespace sp_box2d
