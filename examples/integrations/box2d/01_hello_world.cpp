// Box2D + SDLPainter dizisi, örnek 01: hello world.
// Bölüm 0: boş pencere. Bölüm 2'de kamera, bölüm 3'te fizik eklenir.
#include <sdl_painter/app/application.h>

namespace sp = sdl_painter;

namespace {

class HelloWorldApp final : public sp::Application {
 public:
  using Application::Application;

 protected:
  void OnRender(sp::Painter& painter) override {
    painter.Clear(sp::Color{24, 26, 33, 255});
  }

  void OnKeyDown(const sp::KeyEvent& event) override {
    if (event.key == sp::Key::kEscape) {
      Quit();
    }
  }
};

}  // namespace

int main() {
  sp::AppConfig config;
  config.title = "Box2D + SDLPainter: 01 hello world";
  config.width = 1280;
  config.height = 720;
  HelloWorldApp app(config);
  return app.Run();
}
