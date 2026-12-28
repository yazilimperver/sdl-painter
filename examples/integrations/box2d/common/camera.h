#pragma once

#include <sdl_painter/geometry.h>

#include <algorithm>
#include <box2d/math_functions.h>
#include <numbers>

namespace sp_box2d {

/// @brief Dünya (metre, y yukarı) ile ekran (piksel, y aşağı) arasındaki
///        dönüşüm.
///
/// Kamera, ekranın ortasına düşen dünya noktası (merkez) ve yakınlaştırma
/// (piksel/metre) ile tanımlanır. Bütün üyeler `constexpr`: dönüşümler
/// derleme anında da hesaplanabilir ve testlerde `static_assert` ile
/// denetlenir.
///
/// Dönüşüm CPU'da yapılır, Painter'ın dönüşümüne (Scale) bırakılmaz: SDLPainter
/// kalem kalınlığını dönüşümden önce uygular; metre ölçeğinde 2 birimlik kalem
/// ekranda 100 piksel olurdu.
class Camera {
 public:
  static constexpr float kMinPixelsPerMeter = 5.0F;
  static constexpr float kMaxPixelsPerMeter = 500.0F;

  constexpr Camera() noexcept = default;

  /// @param center Ekranın ortasına düşen dünya noktası (metre).
  /// @param pixels_per_meter Yakınlaştırma; [kMin, kMax] aralığına kısılır.
  /// @param viewport_width, viewport_height Pencere boyutu (piksel).
  constexpr Camera(b2Vec2 center, float pixels_per_meter, float viewport_width,
                   float viewport_height) noexcept
      : mCenter(center),
        mPixelsPerMeter(std::clamp(pixels_per_meter, kMinPixelsPerMeter,
                                   kMaxPixelsPerMeter)),
        mViewportWidth(viewport_width),
        mViewportHeight(viewport_height) {}

  /// @brief Dünya noktasını ekran pikseline çevirir (y çevrilir).
  [[nodiscard]] constexpr sdl_painter::Point WorldToScreen(
      b2Vec2 world) const noexcept {
    return {
        (0.5F * mViewportWidth) + ((world.x - mCenter.x) * mPixelsPerMeter),
        (0.5F * mViewportHeight) - ((world.y - mCenter.y) * mPixelsPerMeter)};
  }

  /// @brief Ekran pikselini dünya noktasına çevirir; WorldToScreen'in tersi.
  [[nodiscard]] constexpr b2Vec2 ScreenToWorld(
      sdl_painter::Point screen) const noexcept {
    return {
        mCenter.x + ((screen.x - (0.5F * mViewportWidth)) / mPixelsPerMeter),
        mCenter.y - ((screen.y - (0.5F * mViewportHeight)) / mPixelsPerMeter)};
  }

  /// @brief Metre cinsinden uzunluğu piksele çevirir (yarıçap, yarı genişlik).
  [[nodiscard]] constexpr float ToPixels(float meters) const noexcept {
    return meters * mPixelsPerMeter;
  }

  /// @brief Box2D açısını (radyan, y yukarı) Painter::Rotate açısına (derece,
  ///        y aşağı) çevirir. y çevrildiği için işaret tersine döner.
  [[nodiscard]] static constexpr float ToScreenDegrees(float radians) noexcept {
    return -radians * (180.0F / std::numbers::pi_v<float>);
  }

  /// @brief Pencere boyutu değişince çağrılır.
  constexpr void SetViewport(float width, float height) noexcept {
    mViewportWidth = width;
    mViewportHeight = height;
  }

  /// @brief Ekranın ortasına düşecek dünya noktasını ayarlar.
  constexpr void SetCenter(b2Vec2 center) noexcept { mCenter = center; }

  /// @brief Görüntüyü ekran pikseli cinsinden kaydırır: fareyle sürüklerken
  ///        imlecin altındaki nokta imleçle birlikte gider.
  constexpr void Pan(float dx_pixels, float dy_pixels) noexcept {
    mCenter.x -= dx_pixels / mPixelsPerMeter;
    mCenter.y += dy_pixels / mPixelsPerMeter;
  }

  /// @brief @p anchor ekran noktasının altındaki dünya noktası yerinde
  ///        kalacak biçimde yakınlaştırır (fare tekerleği).
  /// @param factor 1'den büyükse yakınlaşır; sonuç [kMin, kMax]'a kısılır.
  constexpr void ZoomAt(sdl_painter::Point anchor, float factor) noexcept {
    const b2Vec2 anchor_world = ScreenToWorld(anchor);
    mPixelsPerMeter = std::clamp(mPixelsPerMeter * factor, kMinPixelsPerMeter,
                                 kMaxPixelsPerMeter);
    mCenter.x = anchor_world.x -
                ((anchor.x - (0.5F * mViewportWidth)) / mPixelsPerMeter);
    mCenter.y = anchor_world.y +
                ((anchor.y - (0.5F * mViewportHeight)) / mPixelsPerMeter);
  }

  [[nodiscard]] constexpr b2Vec2 Center() const noexcept { return mCenter; }
  [[nodiscard]] constexpr float PixelsPerMeter() const noexcept {
    return mPixelsPerMeter;
  }
  [[nodiscard]] constexpr float ViewportWidth() const noexcept {
    return mViewportWidth;
  }
  [[nodiscard]] constexpr float ViewportHeight() const noexcept {
    return mViewportHeight;
  }

 private:
  b2Vec2 mCenter{0.0F, 0.0F};
  float mPixelsPerMeter{50.0F};
  float mViewportWidth{800.0F};
  float mViewportHeight{600.0F};
};

}  // namespace sp_box2d
