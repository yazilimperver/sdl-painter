// Box2D + SDLPainter dizisi, örnek 01: hello world.
// Bölüm 3: sabit adımlı fizik, ara değerli çizim, tıklayarak gövde ekleme ve
// HUD. Bölüm 4: D tuşuyla Box2D'nin kendi çizimi (debug draw) üstüne.
#include <sdl_painter/app/application.h>
#include <sdl_painter/font.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <format>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "body.h"
#include "camera.h"
#include "debug_draw.h"
#include "interpolation.h"
#include "system_font.h"
#include "world.h"

namespace sp = sdl_painter;

namespace {

constexpr sp::Color kBackground{24, 26, 33, 255};
constexpr sp::Color kGridMinor{44, 48, 58, 255};
constexpr sp::Color kGridMajor{70, 76, 90, 255};
constexpr sp::Color kAxisX{200, 80, 80, 255};
constexpr sp::Color kAxisY{80, 190, 100, 255};
constexpr sp::Color kGround{96, 102, 116, 255};
constexpr sp::Color kOutline{16, 18, 22, 255};
constexpr sp::Color kHudText{220, 224, 232, 255};
constexpr std::array kPalette{
    sp::Color{88, 166, 255, 255}, sp::Color{255, 166, 77, 255},
    sp::Color{126, 211, 129, 255}, sp::Color{237, 106, 126, 255},
    sp::Color{191, 146, 255, 255}};

/// Bu yüksekliğin altına düşen gövdeler silinir (zeminden düşenler).
constexpr float kKillHeight = -20.0F;

/// Bir gövdenin çizilecek biçimi; sol tıkla eklenecek biçimi de seçer.
enum class Shape { kBox, kCircle };

/// @brief Çizilecek bir gövde: tutamak, biçim, renk ve önceki adımdaki hal.
///
/// Değer tipi: tutamak gövdenin sahibi olmadığı için kopyalamak ucuz ve
/// güvenli. Gövdenin sahibi dünya.
struct BodyVisual {
  sp_box2d::Body body{};
  Shape shape{Shape::kBox};
  b2Vec2 half_extents{0.5F, 0.5F};  ///< Kutu: yarı boyutlar; daire: x yarıçap.
  sp::Color color{};
  b2Transform previous{b2Transform_identity};  ///< Ara değer için.
};

class HelloWorldApp final : public sp::Application {
 public:
  using Application::Application;

 protected:
  // İki argümanlı OnRender'ı override ediyoruz; tek argümanlı taban sürüm
  // gizlenmesin (GCC/Clang -Woverloaded-virtual).
  using Application::OnRender;

  bool OnInit() override {
    if (const std::optional<std::string> path = sp_box2d::FindSystemFont()) {
      auto font = std::make_shared<sp::Font>(*path, 16);
      if (font->IsValid()) {
        mFont = std::move(font);
      }
    }
    ResetScene();
    return true;
  }

  // kFixed modunda dt her zaman 1 / fixed_update_hz.
  void OnUpdate(float dt) override {
    // Önce bu hali sakla. Duraklatılmışken de: önceki = şimdiki olunca ara
    // değer alpha ne olursa olsun aynı yeri verir, çizim titremez.
    for (BodyVisual& visual : mVisuals) {
      visual.previous = visual.body.Transform();
    }
    if (mPaused) {
      return;
    }
    mWorld.Step(dt);
    ++mStepCount;
    RemoveFallenBodies();
  }

  void OnRender(sp::Painter& painter, float alpha) override {
    mCamera.SetViewport(static_cast<float>(Width()),
                        static_cast<float>(Height()));
    painter.Clear(kBackground);
    DrawGrid(painter);
    const float blend = mInterpolate ? alpha : 1.0F;
    for (const BodyVisual& visual : mVisuals) {
      DrawBody(painter, visual, blend);
    }
    if (mShowDebugDraw) {
      // Yarı saydam üst katman: altındaki kendi çizimimiz de görünsün.
      // Debug draw son fizik halini çizer, ara değer yapmaz; hızlı
      // gövdelerde iki çizim arasındaki küçük kayma bundandır.
      painter.Save();
      painter.SetOpacity(0.6F);
      mDebugDraw.Draw(mWorld, painter, mCamera);
      painter.Restore();
    }
    DrawHud(painter);
  }

  void OnMouseWheel(const sp::MouseWheelEvent& event) override {
    // Bir tık %10 yakınlaştırır; imlecin altındaki nokta yerinde kalır.
    mCamera.ZoomAt({event.mouse_x, event.mouse_y}, std::pow(1.1F, event.dy));
  }

  void OnMouseButtonDown(const sp::MouseButtonEvent& event) override {
    if (event.button == sp::MouseButton::kLeft) {
      AddBodyAt(mCamera.ScreenToWorld({event.x, event.y}));
    } else if (event.button == sp::MouseButton::kRight) {
      mPanning = true;
    }
  }

  void OnMouseButtonUp(const sp::MouseButtonEvent& event) override {
    if (event.button == sp::MouseButton::kRight) {
      mPanning = false;
    }
  }

  void OnMouseMove(const sp::MouseMoveEvent& event) override {
    if (mPanning) {
      mCamera.Pan(event.dx, event.dy);
    }
  }

  void OnKeyDown(const sp::KeyEvent& event) override {
    if (event.repeat) {
      return;  // Basılı tutulan tuş aç/kapa ayarlarını sürekli çevirmesin.
    }
    switch (event.key) {
      case sp::Key::kEscape:
        Quit();
        break;
      case sp::Key::kR:
        mCamera = kInitialCamera;
        ResetScene();
        break;
      case sp::Key::kSpace:
        mPaused = !mPaused;
        break;
      case sp::Key::kI:
        mInterpolate = !mInterpolate;
        break;
      case sp::Key::kD:
        mShowDebugDraw = !mShowDebugDraw;
        break;
      case sp::Key::k1:
        mTool = Shape::kBox;
        break;
      case sp::Key::k2:
        mTool = Shape::kCircle;
        break;
      default:
        break;
    }
  }

 private:
  static constexpr sp_box2d::Camera kInitialCamera{
      {0.0F, 5.0F}, 50.0F, 1280.0F, 720.0F};

  /// Dünyayı baştan kurar: zemin, dört sıralık bir kutu piramidi ve bir top.
  void ResetScene() {
    // Önce tutamakları bırak, sonra dünyayı değiştir: taşıma ataması eski
    // dünyayı bütün gövdeleriyle birlikte yok eder.
    mVisuals.clear();
    mWorld = sp_box2d::World{};
    mStepCount = 0;
    mNextColor = 0;

    // Zeminin üst yüzü y = 0'da, ızgaranın kırmızı ekseninde.
    AddBox({.position = {0.0F, -0.5F},
            .half_width = 12.0F,
            .half_height = 0.5F,
            .type = b2_staticBody},
           kGround);
    constexpr int kRows = 4;
    for (int row = 0; row < kRows; ++row) {
      for (int i = 0; i < kRows - row; ++i) {
        const float x =
            static_cast<float>(i) - 0.5F * static_cast<float>(kRows - row - 1);
        const float y = 0.5F + static_cast<float>(row);
        AddBox({.position = {x, y}}, NextColor());
      }
    }
    AddCircle({.position = {-6.0F, 8.0F}, .material = {.restitution = 0.5F}},
              NextColor());
  }

  void AddBodyAt(b2Vec2 position) {
    if (mTool == Shape::kBox) {
      AddBox({.position = position}, NextColor());
    } else {
      AddCircle({.position = position}, NextColor());
    }
  }

  void AddBox(const sp_box2d::BoxSpec& spec, sp::Color color) {
    const sp_box2d::Body body = sp_box2d::CreateBox(mWorld, spec);
    // previous'u şimdiki halle başlat: yoksa ilk karede gövde orijinden
    // (birim dönüşümden) kayarak gelir.
    mVisuals.push_back({.body = body,
                        .shape = Shape::kBox,
                        .half_extents = {spec.half_width, spec.half_height},
                        .color = color,
                        .previous = body.Transform()});
  }

  void AddCircle(const sp_box2d::CircleSpec& spec, sp::Color color) {
    const sp_box2d::Body body = sp_box2d::CreateCircle(mWorld, spec);
    mVisuals.push_back({.body = body,
                        .shape = Shape::kCircle,
                        .half_extents = {spec.radius, spec.radius},
                        .color = color,
                        .previous = body.Transform()});
  }

  sp::Color NextColor() {
    const sp::Color color = kPalette[mNextColor % kPalette.size()];
    ++mNextColor;
    return color;
  }

  /// Zeminden düşüp kaybolan gövdeleri siler; böylece sayıları sınırsız
  /// büyümez.
  void RemoveFallenBodies() {
    for (BodyVisual& visual : mVisuals) {
      if (visual.body.Position().y < kKillHeight) {
        visual.body.Destroy();  // Tutamağı da null yapar.
      }
    }
    std::erase_if(mVisuals, [](const BodyVisual& visual) {
      return !visual.body.IsValid();
    });
  }

  /// Gövdeyi önceki ve son hali arasında ara değerle çizer. Dönüşüm CPU'da:
  /// kamera metreyi piksele çevirir, Painter yalnızca piksel uzayında
  /// öteleyip döndürür; kalem kalınlığı bu yüzden pikselde kalır.
  void DrawBody(sp::Painter& painter, const BodyVisual& visual,
                float alpha) const {
    const b2Transform transform =
        sp_box2d::Interpolate(visual.previous, visual.body.Transform(), alpha);
    const sp::Point center = mCamera.WorldToScreen(transform.p);

    painter.Save();
    painter.Translate(center.x, center.y);
    painter.Rotate(
        sp_box2d::Camera::ToScreenDegrees(b2Rot_GetAngle(transform.q)));
    painter.SetBrush(sp::Brush(visual.color));
    painter.SetPen(sp::Pen(kOutline, 1.0F));
    if (visual.shape == Shape::kCircle) {
      const float radius = mCamera.ToPixels(visual.half_extents.x);
      painter.FillCircle(0.0F, 0.0F, radius);
      painter.DrawCircle(0.0F, 0.0F, radius);
      // Dönüş görünsün diye yerel x ekseni boyunca bir yarıçap.
      painter.DrawLine(0.0F, 0.0F, radius, 0.0F);
    } else {
      const float w = mCamera.ToPixels(visual.half_extents.x);
      const float h = mCamera.ToPixels(visual.half_extents.y);
      painter.FillRect(-w, -h, 2.0F * w, 2.0F * h);
      painter.DrawRect(-w, -h, 2.0F * w, 2.0F * h);
    }
    painter.Restore();
  }

  void DrawHud(sp::Painter& painter) const {
    if (!mFont) {
      return;  // Font bulunamadıysa örnek metinsiz çalışır.
    }
    const std::string text = std::format(
        "Gövde: {}   Adım: {}   {:.0f} FPS{}\n"
        "Eklenecek: {}   Ara değer: {}   Box2D çizimi: {}   {:.0f} "
        "piksel/metre\n"
        "Sol tık: ekle   1/2: kutu/daire   Boşluk: duraklat   I: ara değer"
        "   D: Box2D çizimi   R: sıfırla",
        mVisuals.size(), mStepCount, Fps(), mPaused ? "   DURAKLATILDI" : "",
        mTool == Shape::kBox ? "kutu" : "daire",
        mInterpolate ? "açık" : "kapalı", mShowDebugDraw ? "açık" : "kapalı",
        mCamera.PixelsPerMeter());
    painter.SetFont(mFont);
    painter.SetPen(sp::Pen(kHudText));
    painter.DrawText(12.0F, 24.0F, text);
  }

  // Görünen dünya dikdörtgenini kaplayan 1 m'lik ızgara; her 5 m bir kalın
  // çizgi, eksenler renkli. Kalem kalınlıkları piksel: yakınlaştırınca
  // değişmez.
  void DrawGrid(sp::Painter& painter) const {
    const float width = mCamera.ViewportWidth();
    const float height = mCamera.ViewportHeight();
    const b2Vec2 top_left = mCamera.ScreenToWorld({0.0F, 0.0F});
    const b2Vec2 bottom_right = mCamera.ScreenToWorld({width, height});

    for (auto x = static_cast<int>(std::floor(top_left.x));
         x <= static_cast<int>(std::ceil(bottom_right.x)); ++x) {
      const float sx = mCamera.WorldToScreen({static_cast<float>(x), 0.0F}).x;
      painter.SetPen(LinePen(x, kAxisY));
      painter.DrawLine(sx, 0.0F, sx, height);
    }
    for (auto y = static_cast<int>(std::floor(bottom_right.y));
         y <= static_cast<int>(std::ceil(top_left.y)); ++y) {
      const float sy = mCamera.WorldToScreen({0.0F, static_cast<float>(y)}).y;
      painter.SetPen(LinePen(y, kAxisX));
      painter.DrawLine(0.0F, sy, width, sy);
    }
  }

  // 0 ekseni kendi renginde, 5'in katları kalın, diğerleri ince.
  static sp::Pen LinePen(int meters, sp::Color axis_color) {
    if (meters == 0) {
      return sp::Pen(axis_color, 2.0F);
    }
    return (meters % 5 == 0) ? sp::Pen(kGridMajor, 1.5F)
                             : sp::Pen(kGridMinor, 1.0F);
  }

  sp_box2d::World mWorld;
  std::vector<BodyVisual> mVisuals;
  sp_box2d::Camera mCamera{kInitialCamera};
  sp_box2d::DebugDraw mDebugDraw;
  std::shared_ptr<sp::Font> mFont;  ///< Painter::SetFont paylaşılan ister.
  Shape mTool{Shape::kBox};
  std::size_t mNextColor{0};
  uint64_t mStepCount{0};
  bool mPanning{false};
  bool mPaused{false};
  bool mInterpolate{true};
  bool mShowDebugDraw{false};
};

}  // namespace

int main() {
  // AppConfig'te designated initializer kullanılmıyor: stats_overlay_font
  // alanının varsayılan ilklendiricisi olmadığı için GCC ve Clang -Wextra ile
  // -Wmissing-field-initializers uyarısı verir. Alanların hepsinin varsayılanı
  // var; yalnızca değişenleri atamak yeterli.
  sp::AppConfig config;
  config.title = "Box2D + SDLPainter: 01 hello world";
  config.width = 1280;
  config.height = 720;
  // Fizik saniyede 60 sabit adım; çizim kare hızında, arada ara değerle.
  config.timing = sp::TimingMode::kFixed;
  config.fixed_update_hz = 60;
  HelloWorldApp app(config);
  return app.Run();
}
