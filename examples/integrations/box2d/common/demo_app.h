#pragma once

#include <sdl_painter/app/application.h>
#include <sdl_painter/font.h>

#include <memory>
#include <string>

#include "camera.h"

namespace sp_box2d {

/// @brief Örneklerin ortak pencere ayarları: 1280 x 720, saniyede 60 sabit
///        fizik adımı.
[[nodiscard]] sdl_painter::AppConfig MakeDemoConfig(std::string title);

/// @brief Örneklerin ortak uygulama tabanı: kamera, fare ve HUD yazısı.
///
/// - Tekerlek imleçte yakınlaştırır, sağ tuşla sürüklemek kaydırır, Esc çıkar.
/// - Tuş tekrarları (basılı tutulan tuş) türeyen sınıfa iletilmez.
/// - Sol tuş ve imleç, dünya koordinatına çevrilmiş olarak iletilir.
///
/// SDLPainter'ın olay fonksiyonları burada `final`: türeyen sınıf onları
/// değil, aşağıdaki sanal fonksiyonları override eder. Böylece ortak davranış
/// yanlışlıkla kaybolmaz (NVI, bkz. @ref Scene::Step).
class DemoApp : public sdl_painter::Application {
 public:
  explicit DemoApp(const sdl_painter::AppConfig& config,
                   const Camera& camera = {});

 protected:
  /// @brief HUD fontunu yükler. Override eden sınıf bunu da çağırmalı.
  bool OnInit() override;

  /// @brief Tuşa basıldı (tekrar değil; Esc iletilmez).
  virtual void OnKeyPressed(sdl_painter::Key key) { (void)key; }

  /// @brief Tuş bırakıldı.
  virtual void OnKeyReleased(sdl_painter::Key key) { (void)key; }

  /// @brief Sol tuşa basıldı; @p world imlecin dünya konumu (metre).
  virtual void OnPointerDown(b2Vec2 world) { (void)world; }

  /// @brief İmleç hareket etti (sol tuş basılı olsun ya da olmasın).
  virtual void OnPointerMove(b2Vec2 world) { (void)world; }

  /// @brief Sol tuş bırakıldı.
  virtual void OnPointerUp() {}

  /// @brief Kare başı: kamerayı pencere boyutuna uydurur, ekranı temizler.
  void BeginFrame(sdl_painter::Painter& painter);

  /// @brief Sol üst köşeye yazı; font bulunamadıysa bir şey yapmaz.
  void DrawHud(sdl_painter::Painter& painter, const std::string& text) const;

  [[nodiscard]] Camera& GetCamera() noexcept { return mCamera; }
  [[nodiscard]] const Camera& GetCamera() const noexcept { return mCamera; }

 private:
  void OnKeyDown(const sdl_painter::KeyEvent& event) final;
  void OnKeyUp(const sdl_painter::KeyEvent& event) final;
  void OnMouseButtonDown(const sdl_painter::MouseButtonEvent& event) final;
  void OnMouseButtonUp(const sdl_painter::MouseButtonEvent& event) final;
  void OnMouseMove(const sdl_painter::MouseMoveEvent& event) final;
  void OnMouseWheel(const sdl_painter::MouseWheelEvent& event) final;

  Camera mCamera;
  std::shared_ptr<sdl_painter::Font> mFont;  ///< SetFont paylaşılan ister.
  bool mPanning{false};
};

}  // namespace sp_box2d
