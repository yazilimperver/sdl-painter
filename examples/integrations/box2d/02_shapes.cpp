// Box2D + SDLPainter dizisi, örnek 02: şekiller.
// Bölüm 5: bütün şekil tipleri, zincir arazi ve uyku. Pencere, tuşlar ve
// çizim SceneApp'te (Bölüm 6).
#include <array>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <numbers>
#include <optional>
#include <random>
#include <string_view>
#include <vector>

#include "body.h"
#include "camera.h"
#include "scene.h"
#include "scene_app.h"
#include "world.h"

namespace sp = sdl_painter;

namespace {

/// @brief Sırayla farklı tipte, rastgele boyutlu gövde bırakır.
///
/// Sabit tohumlu: sahne her kurulduğunda aynı diziyi üretir, bu da bir
/// davranışı yeniden görmeyi kolaylaştırır.
class ShapeDropper {
 public:
  explicit ShapeDropper(uint32_t seed) : mRandom(seed) {}

  [[nodiscard]] float Uniform(float low, float high) {
    return std::uniform_real_distribution<float>(low, high)(mRandom);
  }

  sp_box2d::Body Drop(sp_box2d::World& world, b2Vec2 position) {
    const float size = Uniform(0.25F, 0.6F);
    const float angle =
        Uniform(-std::numbers::pi_v<float>, std::numbers::pi_v<float>);
    switch (mNext++ % 5) {
      case 0:
        return sp_box2d::CreateBox(world, {.position = position,
                                           .angle = angle,
                                           .half_width = size,
                                           .half_height = 0.6F * size});
      case 1:
        return sp_box2d::CreateBox(world, {.position = position,
                                           .angle = angle,
                                           .half_width = 0.7F * size,
                                           .half_height = 0.7F * size,
                                           .rounding = 0.3F * size});
      case 2:
        return sp_box2d::CreateCircle(world,
                                      {.position = position, .radius = size});
      case 3:
        return sp_box2d::CreateCapsule(world, {.position = position,
                                               .angle = angle,
                                               .half_length = size,
                                               .radius = 0.5F * size});
      default:
        return DropRandomPolygon(world, position, size);
    }
  }

 private:
  // Bir çemberin çevresinde rastgele 6 nokta; zarfları dışbükey bir poligon.
  // Noktalar birbirine çok yakın düşerse zarf kurulamaz: o zaman daire.
  sp_box2d::Body DropRandomPolygon(sp_box2d::World& world, b2Vec2 position,
                                   float size) {
    std::array<b2Vec2, 6> points{};
    for (b2Vec2& point : points) {
      const float a = Uniform(0.0F, 2.0F * std::numbers::pi_v<float>);
      point = {size * std::cos(a), size * std::sin(a)};
    }
    if (const std::optional<b2Polygon> polygon =
            sp_box2d::MakeConvexPolygon(points)) {
      return sp_box2d::CreatePolygon(
          world, {.position = position, .polygon = *polygon});
    }
    return sp_box2d::CreateCircle(world,
                                  {.position = position, .radius = size});
  }

  std::mt19937 mRandom;
  int32_t mNext{0};
};

/// Bütün şekil tipleri yan yana.
class ShapesScene final : public sp_box2d::Scene {
 public:
  ShapesScene() {
    sp_box2d::World& world = GetWorld();
    sp_box2d::CreateBox(world, {.position = {0.0F, -0.5F},
                                .half_width = 14.0F,
                                .half_height = 0.5F,
                                .type = b2_staticBody});
    // Statik tek doğru parçası: rampa.
    sp_box2d::CreateSegment(
        world, {.point1 = {-12.0F, 6.0F}, .point2 = {-8.0F, 2.0F}});

    sp_box2d::CreateBox(world, {.position = {-7.5F, 7.0F}});
    sp_box2d::CreateBox(world, {.position = {-5.0F, 7.0F},
                                .half_width = 0.35F,
                                .half_height = 0.35F,
                                .rounding = 0.15F});
    sp_box2d::CreateCircle(world, {.position = {-2.5F, 7.0F}});
    sp_box2d::CreateCapsule(world, {.position = {0.0F, 7.0F}, .angle = 0.4F});

    constexpr std::array<b2Vec2, 6> kHexagon{{{0.5F, 0.0F},
                                              {0.25F, 0.43F},
                                              {-0.25F, 0.43F},
                                              {-0.5F, 0.0F},
                                              {-0.25F, -0.43F},
                                              {0.25F, -0.43F}}};
    if (const auto hexagon = sp_box2d::MakeConvexPolygon(kHexagon)) {
      sp_box2d::CreatePolygon(world,
                              {.position = {2.5F, 7.0F}, .polygon = *hexagon});
    }
    // İçbükey yıldız: Box2D zarfını alır, içteki dört köşe atılır ve
    // yuvarlatılmış bir kare kalır.
    constexpr std::array<b2Vec2, 8> kStar{{{0.7F, 0.0F},
                                           {0.2F, 0.2F},
                                           {0.0F, 0.7F},
                                           {-0.2F, 0.2F},
                                           {-0.7F, 0.0F},
                                           {-0.2F, -0.2F},
                                           {0.0F, -0.7F},
                                           {0.2F, -0.2F}}};
    if (const auto star = sp_box2d::MakeConvexPolygon(kStar, 0.1F)) {
      sp_box2d::CreatePolygon(
          world, {.position = {5.0F, 7.0F}, .angle = 0.3F, .polygon = *star});
    }
  }

  [[nodiscard]] std::string_view Name() const override { return "Şekiller"; }
  [[nodiscard]] std::string_view Help() const override {
    return "Boşluk: rastgele şekil bırak";
  }

  bool OnKey(sp::Key key) override {
    if (key != sp::Key::kSpace) {
      return false;
    }
    mDropped.push_back(
        mDropper.Drop(GetWorld(), {mDropper.Uniform(-8.0F, 8.0F), 12.0F}));
    return true;
  }

 protected:
  // Zeminin kenarından düşen gövdeleri siler; yoksa sonsuza dek düşerlerdi.
  void Update(float time_step) override {
    (void)time_step;
    sp_box2d::RemoveBodiesBelow(mDropped, kKillHeight);
  }

 private:
  static constexpr float kKillHeight = -20.0F;

  ShapeDropper mDropper{1};
  std::vector<sp_box2d::Body> mDropped;  ///< Boşlukla bırakılanlar.
};

/// Kapalı bir zincirden tepeli, kenarları yükselen bir çanak.
class TerrainScene final : public sp_box2d::Scene {
 public:
  TerrainScene() {
    // Saat yönünün tersine: alt kenar soldan sağa, üst yüzey sağdan sola.
    // Böylece zincirin çarpışma yüzü dışarı (yukarı) bakar.
    std::vector<b2Vec2> points{{-kHalfWidth, kBottom}, {kHalfWidth, kBottom}};
    for (int32_t i = 0; i <= kSteps; ++i) {
      const float x = kHalfWidth - 2.0F * kHalfWidth * static_cast<float>(i) /
                                       static_cast<float>(kSteps);
      points.push_back({x, Height(x)});
    }
    sp_box2d::CreateChain(GetWorld(),
                          {.points = points, .material = {.friction = 0.8F}});

    for (int32_t i = 0; i < 12; ++i) {
      const float x = -22.0F + 4.0F * static_cast<float>(i);
      mDropper.Drop(GetWorld(), {x, Height(x) + 3.0F});
    }
  }

  [[nodiscard]] std::string_view Name() const override {
    return "Zincir arazi";
  }
  [[nodiscard]] std::string_view Help() const override {
    return "Boşluk: rastgele şekil bırak";
  }
  [[nodiscard]] sp_box2d::Camera InitialCamera() const override {
    return sp_box2d::Camera{{0.0F, 2.0F}, 20.0F, 1280.0F, 720.0F};
  }

  bool OnKey(sp::Key key) override {
    if (key != sp::Key::kSpace) {
      return false;
    }
    const float x = mDropper.Uniform(-20.0F, 20.0F);
    mDropper.Drop(GetWorld(), {x, Height(x) + 8.0F});
    return true;
  }

 private:
  static constexpr float kHalfWidth = 30.0F;
  static constexpr float kBottom = -10.0F;
  static constexpr int32_t kSteps = 60;

  // İki sinüs tepe ve çukurları, x^2 terimi kenarları yükseltir: bırakılan
  // gövdeler çanağın dışına düşmez.
  static float Height(float x) {
    return 1.5F * std::sin(0.3F * x) + 0.6F * std::sin(0.9F * x + 1.0F) +
           0.012F * x * x;
  }

  ShapeDropper mDropper{2};
};

/// Bir kabın içine şekil yağdırır; yığın oturdukça gövdeler uyur (gri).
class RainScene final : public sp_box2d::Scene {
 public:
  RainScene() {
    sp_box2d::World& world = GetWorld();
    sp_box2d::CreateBox(world, {.position = {0.0F, -0.5F},
                                .half_width = 9.0F,
                                .half_height = 0.5F,
                                .type = b2_staticBody});
    for (const float x : {-8.5F, 8.5F}) {
      sp_box2d::CreateBox(world, {.position = {x, 5.0F},
                                  .half_width = 0.5F,
                                  .half_height = 5.0F,
                                  .type = b2_staticBody});
    }
  }

  [[nodiscard]] std::string_view Name() const override { return "Yağmur"; }
  [[nodiscard]] std::string_view Help() const override {
    return "Boşluk: yağmuru başlat/durdur (en çok 200 gövde)";
  }

  bool OnKey(sp::Key key) override {
    if (key != sp::Key::kSpace) {
      return false;
    }
    mRaining = !mRaining;
    return true;
  }

 protected:
  void Update(float time_step) override {
    (void)time_step;
    // Dört adımda bir gövde: 60 Hz'de saniyede 15.
    if (!mRaining || mDropped >= kMaxBodies || ++mTick % 4 != 0) {
      return;
    }
    mDropper.Drop(GetWorld(), {mDropper.Uniform(-7.0F, 7.0F), 14.0F});
    ++mDropped;
  }

 private:
  static constexpr int32_t kMaxBodies = 200;

  ShapeDropper mDropper{3};
  int32_t mTick{0};
  int32_t mDropped{0};
  bool mRaining{true};
};

// Sahne listesi: her eleman bir sahne kuran fonksiyon. Yeni sahne eklemek
// için sınıfı yazıp buraya bir satır eklemek yeter.
constexpr std::array<sp_box2d::SceneFactory, 3> kScenes{
    &sp_box2d::MakeScene<ShapesScene>, &sp_box2d::MakeScene<TerrainScene>,
    &sp_box2d::MakeScene<RainScene>};

}  // namespace

int main() {
  sp_box2d::SceneApp app(
      sp_box2d::MakeDemoConfig("Box2D + SDLPainter: 02 shapes"), kScenes);
  return app.Run();
}
