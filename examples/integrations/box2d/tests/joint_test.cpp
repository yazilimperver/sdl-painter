#include "joint.h"

#include <array>
#include <box2d/box2d.h>
#include <gtest/gtest.h>

#include "body.h"
#include "world.h"

namespace sp_box2d {
namespace {

constexpr float kTimeStep = 1.0F / 60.0F;

void StepSeconds(World& world, float seconds) {
  const int steps = static_cast<int>(seconds / kTimeStep);
  for (int i = 0; i < steps; ++i) {
    world.Step(kTimeStep);
  }
}

TEST(Joint, HingeKeepsTheDistanceToThePivot) {
  World world;
  const b2Vec2 pivot{0.0F, 10.0F};
  const Body beam =
      CreateBox(world, {.position = pivot, .type = b2_staticBody});
  const Body bob = CreateCircle(world, {.position = {2.0F, 10.0F}});
  CreateHinge(world, {.body_a = beam, .body_b = bob, .pivot = pivot});

  float lowest = bob.Position().y;
  for (int i = 0; i < 120; ++i) {
    world.Step(kTimeStep);
    EXPECT_NEAR(b2Distance(bob.Position(), pivot), 2.0F, 0.05F);
    lowest = b2MinFloat(lowest, bob.Position().y);
  }

  EXPECT_NEAR(lowest, 8.0F, 0.1F);  // En alt noktadan geçti.
}

TEST(Joint, HingeFrictionHoldsASmallLoad) {
  // Yatay 1 m'lik çubuk (1 kg/m^2 x 0.2 m^2 x 10 m/s^2 x 0.5 m = 1 N m).
  const auto sag_after_quarter_second = [](float friction_torque) {
    World world;
    const Body wall =
        CreateBox(world, {.position = {-0.5F, 5.0F}, .type = b2_staticBody});
    const Body rod = CreateBox(
        world,
        {.position = {0.5F, 5.0F}, .half_width = 0.5F, .half_height = 0.1F});
    CreateHinge(world, {.body_a = wall,
                        .body_b = rod,
                        .pivot = {0.0F, 5.0F},
                        .friction_torque = friction_torque});
    StepSeconds(world, 0.25F);
    return 5.0F - rod.Position().y;
  };

  EXPECT_LT(sag_after_quarter_second(5.0F), 0.02F);
  EXPECT_GT(sag_after_quarter_second(0.0F), 0.1F);
}

TEST(Joint, DestroyingABodyDestroysItsJoint) {
  World world;
  const Body beam = CreateBox(world, {.type = b2_staticBody});
  Body bob = CreateCircle(world, {.position = {2.0F, 0.0F}});
  const b2JointId joint =
      CreateHinge(world, {.body_a = beam, .body_b = bob, .pivot = {}});
  ASSERT_TRUE(b2Joint_IsValid(joint));

  bob.Destroy();

  EXPECT_FALSE(b2Joint_IsValid(joint));
}

// Negatif motor hızı (saat yönünde dönüş) arabayı sağa götürür.
TEST(Joint, WheelMotorDrivesTheCar) {
  World world;
  CreateBox(world, {.position = {0.0F, -1.0F},
                    .half_width = 100.0F,
                    .half_height = 1.0F,
                    .type = b2_staticBody});
  const Body chassis = CreateBox(
      world,
      {.position = {0.0F, 1.0F}, .half_width = 1.5F, .half_height = 0.3F});
  std::array<b2JointId, 2> wheels{};
  for (int i = 0; i < 2; ++i) {
    const Body wheel =
        CreateCircle(world, {.position = {i == 0 ? -1.0F : 1.0F, 0.5F},
                             .radius = 0.4F,
                             .material = {.friction = 1.5F}});
    wheels[static_cast<std::size_t>(i)] = CreateWheel(
        world, {.chassis = chassis, .wheel = wheel, .max_motor_torque = 10.0F});
  }
  StepSeconds(world, 1.0F);
  EXPECT_NEAR(chassis.Position().x, 0.0F, 0.05F);  // Motor hızı 0: fren.

  for (const b2JointId wheel : wheels) {
    b2WheelJoint_SetMotorSpeed(wheel, -10.0F);
  }
  b2Joint_WakeBodies(wheels[0]);
  StepSeconds(world, 2.0F);

  EXPECT_GT(chassis.Position().x, 2.0F);
  EXPECT_NEAR(chassis.Angle(), 0.0F, 0.2F);
}

}  // namespace
}  // namespace sp_box2d
