// Box2D + SDLPainter dizisi, örnek 03: eklemler.
// Bölüm 6: sarkaçlar, asma köprü ve motorlu araba. Sol tuşla her gövde
// sürüklenebilir (SceneApp ve MouseDragger).
#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <optional>
#include <string_view>
#include <vector>

#include "body.h"
#include "camera.h"
#include "joint.h"
#include "scene.h"
#include "scene_app.h"
#include "world.h"

namespace sp = sdl_painter;

namespace {

/// Farklı boylarda üç sarkaç ve bir çift sarkaç.
class PendulumScene final : public sp_box2d::Scene {
 public:
  PendulumScene() {
    sp_box2d::World& world = GetWorld();
    const sp_box2d::Body beam =
        sp_box2d::CreateBox(world, {.position = {0.0F, kBeamHeight},
                                    .half_width = 9.0F,
                                    .half_height = 0.15F,
                                    .type = b2_staticBody});
    IgnoreEachOther(beam);
    // Periyot boyun kareköküyle artar: üçü aynı açıdan bırakılsa da ayrışır.
    constexpr std::array kLengths{2.0F, 3.0F, 4.0F};
    float x = -7.0F;
    for (const float length : kLengths) {
      AddRod(beam, {x, kBeamHeight}, length, kStartAngle);
      x += 3.5F;
    }
    // Çift sarkaç: ikinci çubuk birincinin ucuna bağlı; hareketi kaotik.
    const b2Vec2 pivot{5.0F, kBeamHeight};
    const sp_box2d::Body upper = AddRod(beam, pivot, 2.0F, kDoubleAngle);
    AddRod(upper, RodEnd(pivot, 2.0F, kDoubleAngle), 2.0F, kDoubleAngle);
  }

  [[nodiscard]] std::string_view Name() const override { return "Sarkaçlar"; }
  [[nodiscard]] std::string_view Help() const override {
    return "Çubukları sürükleyip bırak";
  }

 private:
  static constexpr float kBeamHeight = 9.0F;
  static constexpr float kStartAngle = 0.25F * std::numbers::pi_v<float>;
  static constexpr float kDoubleAngle = 0.6F * std::numbers::pi_v<float>;

  // Açı 0'da çubuk aşağı sarkar; pozitif açı saat yönünün tersine.
  static b2Vec2 RodEnd(b2Vec2 pivot, float length, float angle) {
    return {pivot.x + length * std::sin(angle),
            pivot.y - length * std::cos(angle)};
  }

  // Eklem yalnızca bağladığı iki gövdenin çarpışmasını kapatır. Çubukların
  // komşularına ve kirişe takılmaması için hepsi aynı negatif grupta: o
  // gruptaki şekiller birbiriyle çarpışmaz, fare sorgusu ise onları bulur.
  static void IgnoreEachOther(sp_box2d::Body body) {
    b2ShapeId shape{};
    if (b2Body_GetShapes(body.Id(), &shape, 1) == 1) {
      b2Filter filter = b2Shape_GetFilter(shape);
      filter.groupIndex = -1;
      b2Shape_SetFilter(shape, filter);
    }
  }

  // `parent`'a `pivot` noktasında asılı kapsül çubuk.
  sp_box2d::Body AddRod(sp_box2d::Body parent, b2Vec2 pivot, float length,
                        float angle) {
    const sp_box2d::Body rod = sp_box2d::CreateCapsule(
        GetWorld(), {.position = RodEnd(pivot, 0.5F * length, angle),
                     .angle = angle - 0.5F * std::numbers::pi_v<float>,
                     .half_length = 0.5F * length,
                     .radius = 0.12F});
    IgnoreEachOther(rod);
    sp_box2d::CreateHinge(GetWorld(),
                          {.body_a = parent, .body_b = rod, .pivot = pivot});
    return rod;
  }
};

/// İki ayak arasında menteşelerle bağlı tahtalardan bir köprü.
class BridgeScene final : public sp_box2d::Scene {
 public:
  BridgeScene() {
    sp_box2d::World& world = GetWorld();
    const sp_box2d::Body left = AddPier(-1.0F);
    const sp_box2d::Body right = AddPier(1.0F);

    sp_box2d::Body previous = left;
    for (int32_t i = 0; i < kPlankCount; ++i) {
      const float joint_x = -kHalfSpan + kPlankLength * static_cast<float>(i);
      const sp_box2d::Body plank = sp_box2d::CreateBox(
          world, {.position = {joint_x + 0.5F * kPlankLength, kDeckHeight},
                  .half_width = 0.5F * kPlankLength,
                  .half_height = 0.125F,
                  .material = {.density = 2.0F}});
      Connect(previous, plank, joint_x);
      previous = plank;
    }
    Connect(previous, right, kHalfSpan);

    for (const float x : {-3.0F, 0.0F, 3.0F}) {
      DropLoad(x);
    }
  }

  [[nodiscard]] std::string_view Name() const override { return "Köprü"; }
  [[nodiscard]] std::string_view Help() const override {
    return "Boşluk: köprüye yük bırak";
  }

  bool OnKey(sp::Key key) override {
    if (key != sp::Key::kSpace) {
      return false;
    }
    // Yükler köprünün üstünde sırayla farklı yerlere düşer.
    DropLoad(static_cast<float>(mNext * 3 % 11) - 5.0F);
    return true;
  }

 protected:
  void Update(float time_step) override {
    (void)time_step;
    sp_box2d::RemoveBodiesBelow(mLoads, kKillHeight);
  }

 private:
  static constexpr int32_t kPlankCount = 16;
  static constexpr float kPlankLength = 1.0F;
  static constexpr float kHalfSpan =
      0.5F * kPlankLength * static_cast<float>(kPlankCount);
  static constexpr float kDeckHeight = 5.0F;
  static constexpr float kKillHeight = -20.0F;

  // side -1 sol, +1 sağ ayak; üst yüzü tahtalarınkiyle aynı yükseklikte.
  sp_box2d::Body AddPier(float side) {
    constexpr float kHalfWidth = 2.0F;
    constexpr float kHalfHeight = 3.0F;
    return sp_box2d::CreateBox(
        GetWorld(), {.position = {side * (kHalfSpan + kHalfWidth),
                                  kDeckHeight + 0.125F - kHalfHeight},
                     .half_width = kHalfWidth,
                     .half_height = kHalfHeight,
                     .type = b2_staticBody});
  }

  void Connect(sp_box2d::Body a, sp_box2d::Body b, float x) {
    sp_box2d::CreateHinge(GetWorld(), {.body_a = a,
                                       .body_b = b,
                                       .pivot = {x, kDeckHeight},
                                       .friction_torque = 5.0F});
  }

  void DropLoad(float x) {
    const b2Vec2 position{x, kDeckHeight + 5.0F};
    mLoads.push_back(
        mNext % 2 == 0
            ? sp_box2d::CreateBox(GetWorld(), {.position = position})
            : sp_box2d::CreateCircle(GetWorld(), {.position = position}));
    ++mNext;
  }

  std::vector<sp_box2d::Body> mLoads;
  int32_t mNext{0};
};

/// Tekerlek eklemli, motorlu bir araba; kamera arabayı izler.
class CarScene final : public sp_box2d::Scene {
 public:
  CarScene() {
    AddTerrain();
    AddCar({0.0F, 1.0F});
    // Yolda itilecek hafif kutular.
    for (int32_t i = 0; i < 6; ++i) {
      const auto row = static_cast<float>(i % 3);
      const auto column = static_cast<float>(i / 3);
      sp_box2d::CreateBox(GetWorld(),
                          {.position = {12.0F + column, 0.4F + 0.8F * row},
                           .half_width = 0.4F,
                           .half_height = 0.4F,
                           .material = {.density = 0.25F}});
    }
  }

  [[nodiscard]] std::string_view Name() const override { return "Araba"; }
  [[nodiscard]] std::string_view Help() const override {
    return "Sol/sağ ok: sür (bırakınca fren)";
  }
  [[nodiscard]] std::optional<b2Vec2> CameraTarget() const override {
    const b2Vec2 car = mChassis.Position();
    return b2Vec2{car.x, car.y + 2.0F};
  }

  bool OnKey(sp::Key key) override { return SetPedal(key, true); }
  void OnKeyUp(sp::Key key) override { SetPedal(key, false); }

 protected:
  void Update(float time_step) override {
    (void)time_step;
    const float speed = MotorSpeed(CurrentDrive());
    for (const b2JointId wheel : mWheels) {
      b2WheelJoint_SetMotorSpeed(wheel, speed);
    }
    if (speed != 0.0F) {
      b2Joint_WakeBodies(mWheels.front());  // Duran araba uyumuş olabilir.
    }
  }

 private:
  enum class Drive { kReverse, kBrake, kForward };

  static constexpr float kMotorSpeed = 25.0F;  ///< rad/s

  [[nodiscard]] Drive CurrentDrive() const {
    if (mLeftHeld == mRightHeld) {
      return Drive::kBrake;  // Hiçbiri ya da ikisi birden.
    }
    return mRightHeld ? Drive::kForward : Drive::kReverse;
  }

  // Pozitif açısal hız saat yönünün tersine: sağa gitmek için negatif.
  [[nodiscard]] static float MotorSpeed(Drive drive) {
    switch (drive) {
      case Drive::kForward:
        return -kMotorSpeed;
      case Drive::kReverse:
        return kMotorSpeed;
      case Drive::kBrake:
        break;
    }
    return 0.0F;
  }

  bool SetPedal(sp::Key key, bool held) {
    if (key == sp::Key::kLeft) {
      mLeftHeld = held;
      return true;
    }
    if (key == sp::Key::kRight) {
      mRightHeld = held;
      return true;
    }
    return false;
  }

  void AddCar(b2Vec2 position) {
    sp_box2d::World& world = GetWorld();
    constexpr std::array<b2Vec2, 6> kHull{{{-1.5F, -0.4F},
                                           {1.5F, -0.4F},
                                           {1.5F, 0.0F},
                                           {0.2F, 0.7F},
                                           {-1.1F, 0.7F},
                                           {-1.5F, 0.1F}}};
    // Sabit ve dışbükey olduğu bilinen noktalar: value() boşsa istisna atar.
    mChassis = sp_box2d::CreatePolygon(
        world, {.position = position,
                .polygon = sp_box2d::MakeConvexPolygon(kHull, 0.05F).value(),
                .material = {.friction = 0.2F}});
    constexpr std::array kWheelOffsets{-1.0F, 1.0F};
    for (std::size_t i = 0; i < mWheels.size(); ++i) {
      const sp_box2d::Body wheel = sp_box2d::CreateCircle(
          world,
          {.position = {position.x + kWheelOffsets[i], position.y - 0.5F},
           .radius = 0.4F,
           .material = {.density = 2.0F, .friction = 1.5F}});
      mWheels[i] = sp_box2d::CreateWheel(
          world,
          {.chassis = mChassis, .wheel = wheel, .max_motor_torque = 5.0F});
    }
  }

  // Kapalı zincir: alt kenar soldan sağa, yüzey sağdan sola (yüz yukarı).
  void AddTerrain() {
    std::vector<b2Vec2> points{{kLeft, -10.0F}, {kRight, -10.0F}};
    points.push_back({kRight, kWallHeight});
    for (float x = kRight - 1.0F; x > kLeft; x -= 1.0F) {
      points.push_back({x, Height(x)});
    }
    points.push_back({kLeft, kWallHeight});
    sp_box2d::CreateChain(GetWorld(),
                          {.points = points, .material = {.friction = 0.9F}});
  }

  // Başlangıç düz; x = 18'den sonra giderek büyüyen tepeler.
  static float Height(float x) {
    constexpr float kFlatEnd = 18.0F;
    if (x <= kFlatEnd) {
      return 0.0F;
    }
    const float d = x - kFlatEnd;
    return std::fmin(0.02F * d, 1.5F) * (1.0F - std::cos(0.35F * d));
  }

  static constexpr float kLeft = -15.0F;
  static constexpr float kRight = 150.0F;
  static constexpr float kWallHeight = 12.0F;  ///< Uçlarda duvar.

  sp_box2d::Body mChassis;
  std::array<b2JointId, 2> mWheels{};
  bool mLeftHeld{false};
  bool mRightHeld{false};
};

constexpr std::array<sp_box2d::SceneFactory, 3> kScenes{
    &sp_box2d::MakeScene<PendulumScene>, &sp_box2d::MakeScene<BridgeScene>,
    &sp_box2d::MakeScene<CarScene>};

}  // namespace

int main() {
  sp_box2d::SceneApp app(
      sp_box2d::MakeDemoConfig("Box2D + SDLPainter: 03 joints"), kScenes);
  return app.Run();
}
