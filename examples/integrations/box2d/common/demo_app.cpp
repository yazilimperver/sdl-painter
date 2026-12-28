#include "demo_app.h"

#include <cmath>
#include <optional>
#include <utility>

#include "system_font.h"

namespace sp_box2d {

namespace sp = sdl_painter;

namespace {

constexpr sp::Color kBackground{24, 26, 33, 255};
constexpr sp::Color kHudText{220, 224, 232, 255};

}  // namespace

sp::AppConfig MakeDemoConfig(std::string title) {
  // Designated initializer kullanılmıyor: stats_overlay_font alanının
  // varsayılan ilklendiricisi olmadığı için GCC ve Clang -Wextra ile
  // -Wmissing-field-initializers uyarısı verir.
  sp::AppConfig config;
  config.title = std::move(title);
  config.width = 1280;
  config.height = 720;
  config.timing = sp::TimingMode::kFixed;
  config.fixed_update_hz = 60;
  return config;
}

DemoApp::DemoApp(const sp::AppConfig& config, const Camera& camera)
    : Application(config), mCamera(camera) {}

bool DemoApp::OnInit() {
  if (const std::optional<std::string> path = FindSystemFont()) {
    auto font = std::make_shared<sp::Font>(*path, 16);
    if (font->IsValid()) {
      mFont = std::move(font);
    }
  }
  return true;
}

void DemoApp::BeginFrame(sp::Painter& painter) {
  mCamera.SetViewport(static_cast<float>(Width()),
                      static_cast<float>(Height()));
  painter.Clear(kBackground);
}

void DemoApp::DrawHud(sp::Painter& painter, const std::string& text) const {
  if (!mFont) {
    return;
  }
  painter.SetFont(mFont);
  painter.SetPen(sp::Pen(kHudText));
  painter.DrawText(12.0F, 24.0F, text);
}

void DemoApp::OnKeyDown(const sp::KeyEvent& event) {
  if (event.repeat) {
    return;  // Basılı tutulan tuş aç/kapa ayarlarını sürekli çevirmesin.
  }
  if (event.key == sp::Key::kEscape) {
    Quit();
    return;
  }
  OnKeyPressed(event.key);
}

void DemoApp::OnKeyUp(const sp::KeyEvent& event) {
  OnKeyReleased(event.key);
}

void DemoApp::OnMouseButtonDown(const sp::MouseButtonEvent& event) {
  if (event.button == sp::MouseButton::kLeft) {
    OnPointerDown(mCamera.ScreenToWorld({event.x, event.y}));
  } else if (event.button == sp::MouseButton::kRight) {
    mPanning = true;
  }
}

void DemoApp::OnMouseButtonUp(const sp::MouseButtonEvent& event) {
  if (event.button == sp::MouseButton::kLeft) {
    OnPointerUp();
  } else if (event.button == sp::MouseButton::kRight) {
    mPanning = false;
  }
}

void DemoApp::OnMouseMove(const sp::MouseMoveEvent& event) {
  if (mPanning) {
    mCamera.Pan(event.dx, event.dy);
  }
  OnPointerMove(mCamera.ScreenToWorld({event.x, event.y}));
}

void DemoApp::OnMouseWheel(const sp::MouseWheelEvent& event) {
  // Bir tık %10 yakınlaştırır; imlecin altındaki nokta yerinde kalır.
  mCamera.ZoomAt({event.mouse_x, event.mouse_y}, std::pow(1.1F, event.dy));
}

}  // namespace sp_box2d
