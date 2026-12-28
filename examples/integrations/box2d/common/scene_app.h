#pragma once

#include <cstddef>
#include <memory>
#include <span>

#include "debug_draw.h"
#include "demo_app.h"
#include "mouse_dragger.h"
#include "scene.h"

namespace sp_box2d {

/// @brief Sahne listesini gösteren uygulama: 1..9 sahne, R yeniden kur, P
///        duraklat, B AABB, C temaslar; sol tuşla gövde sürükleme.
///
/// Çizimin tamamını debug draw yapar.
class SceneApp : public DemoApp {
 public:
  /// @param scenes Boş olmayan sahne listesi (en çok 9). Kopyalanmaz;
  ///        uygulamadan uzun yaşamalı (ör. `static constexpr` bir dizi).
  SceneApp(const sdl_painter::AppConfig& config,
           std::span<const SceneFactory> scenes);

 protected:
  bool OnInit() override;
  void OnUpdate(float dt) override;
  void OnRender(sdl_painter::Painter& painter) override;
  void OnKeyPressed(sdl_painter::Key key) override;
  void OnKeyReleased(sdl_painter::Key key) override;
  void OnPointerDown(b2Vec2 world) override;
  void OnPointerMove(b2Vec2 world) override;
  void OnPointerUp() override;

 private:
  void LoadScene(std::size_t index);
  void DrawSceneHud(sdl_painter::Painter& painter) const;

  std::span<const SceneFactory> mScenes;
  std::unique_ptr<Scene> mScene;
  MouseDragger mDragger;  ///< mScene'den sonra: ondan önce yıkılır.
  std::size_t mSceneIndex{0};
  DebugDraw mDebugDraw;
  DebugDrawOptions mOptions;
  bool mPaused{false};
};

}  // namespace sp_box2d
