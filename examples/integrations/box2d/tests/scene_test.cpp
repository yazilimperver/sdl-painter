#include "scene.h"

#include <array>
#include <box2d/box2d.h>
#include <cstdint>
#include <gtest/gtest.h>
#include <memory>
#include <string_view>
#include <type_traits>

#include "body.h"

namespace sp_box2d {
namespace {

// Çok biçimli taban: kopyalanamaz, taşınamaz, yıkıcısı sanal.
static_assert(!std::is_copy_constructible_v<Scene>);
static_assert(!std::is_move_constructible_v<Scene>);
static_assert(std::has_virtual_destructor_v<Scene>);
static_assert(std::is_abstract_v<Scene>);

// Update'in kaç kez ve dünyanın adımından önce mi çağrıldığını kaydeder.
class CountingScene final : public Scene {
 public:
  CountingScene()
      : mBall(CreateCircle(GetWorld(), {.position = {0.0F, 10.0F}})) {}

  [[nodiscard]] std::string_view Name() const override { return "sayaç"; }

  int32_t mUpdates{0};
  float mBallHeightInUpdate{0.0F};
  Body mBall;

 protected:
  void Update(float time_step) override {
    (void)time_step;
    ++mUpdates;
    mBallHeightInUpdate = mBall.Position().y;
  }
};

TEST(Scene, StepRunsUpdateBeforeTheWorld) {
  CountingScene scene;

  scene.Step(1.0F / 60.0F);

  EXPECT_EQ(scene.mUpdates, 1);
  EXPECT_FLOAT_EQ(scene.mBallHeightInUpdate, 10.0F);  // Henüz düşmemişti.
  EXPECT_LT(scene.mBall.Position().y, 10.0F);         // Sonra dünya ilerledi.
}

TEST(Scene, DestroyingTheSceneDestroysItsWorld) {
  std::unique_ptr<Scene> scene = MakeScene<CountingScene>();
  const b2WorldId id = scene->GetWorld().Id();
  ASSERT_TRUE(b2World_IsValid(id));

  scene.reset();  // Taban sınıf işaretçisiyle silme: sanal yıkıcı gerekir.

  EXPECT_FALSE(b2World_IsValid(id));
}

TEST(Scene, FactoryListBuildsScenes) {
  constexpr std::array<SceneFactory, 1> kFactories{&MakeScene<CountingScene>};

  const std::unique_ptr<Scene> scene = kFactories[0]();

  ASSERT_NE(scene, nullptr);
  EXPECT_EQ(scene->Name(), "sayaç");
  EXPECT_EQ(b2World_GetCounters(scene->GetWorld().Id()).bodyCount, 1);
}

}  // namespace
}  // namespace sp_box2d
