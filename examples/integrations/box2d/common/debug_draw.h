#pragma once

#include <sdl_painter/color.h>
#include <sdl_painter/geometry.h>
#include <sdl_painter/painter.h>

#include <box2d/box2d.h>
#include <cstdint>
#include <span>
#include <vector>

#include "camera.h"
#include "world.h"

namespace sp_box2d {

/// @brief Box2D rengini (0xRRGGBB) SDLPainter rengine çevirir.
[[nodiscard]] constexpr sdl_painter::Color ToColor(
    b2HexColor color, uint8_t alpha = 255) noexcept {
  const auto rgb = static_cast<uint32_t>(color);
  return {static_cast<uint8_t>((rgb >> 16U) & 0xFFU),
          static_cast<uint8_t>((rgb >> 8U) & 0xFFU),
          static_cast<uint8_t>(rgb & 0xFFU), alpha};
}

/// @brief Dolgu rengi: kenar renginin yarı parlaklıkta, opak hali.
///
/// Opak olduğu için üst üste binen dolgu ve kalem çift karışım yapmaz.
[[nodiscard]] constexpr sdl_painter::Color FillColor(
    b2HexColor color) noexcept {
  const sdl_painter::Color edge = ToColor(color);
  return {static_cast<uint8_t>(edge.r / 2), static_cast<uint8_t>(edge.g / 2),
          static_cast<uint8_t>(edge.b / 2), 255};
}

/// @brief Gövdeye göre yerel köşeleri önce dünyaya, sonra ekrana çevirir.
/// @param out Sonuç; önce temizlenir. Çağıran tamponu yeniden kullanabilir.
void ToScreen(std::span<const b2Vec2> local_vertices, b2Transform transform,
              const Camera& camera, std::vector<sdl_painter::Point>& out);

/// @brief Box2D'nin neyi çizeceği.
struct DebugDrawOptions {
  bool shapes{true};     ///< Şekiller.
  bool joints{true};     ///< Eklemler.
  bool bounds{false};    ///< Şekillerin AABB'leri.
  bool contacts{false};  ///< Temas noktaları ve normalleri.
};

/// @brief Box2D'nin `b2DebugDraw` geri çağrılarını Painter'a bağlar.
///
/// Box2D dünyadaki her şekli ve eklemi bir C fonksiyon işaretçisiyle
/// "çiz" diye bildirir; bu sınıf o çağrıları kameradan geçirip Painter
/// çağrılarına çevirir. Dolgular opak, kenarlar ince ve parlak. Yuvarlatılmış
/// poligon (`radius > 0`) çekirdeği 2 x yarıçap kalınlığında, yuvarlak
/// birleşimli bir kalemle çizilerek gerçek biçimiyle görünür (D-13).
class DebugDraw {
 public:
  /// @brief Dünyayı verilen kamerayla çizer.
  void Draw(const World& world, sdl_painter::Painter& painter,
            const Camera& camera, const DebugDrawOptions& options = {});

 private:
  void DrawPolygon(std::span<const b2Vec2> vertices, b2HexColor color);
  void DrawSolidPolygon(b2Transform transform, std::span<const b2Vec2> vertices,
                        float radius, b2HexColor color);
  void DrawCircle(b2Vec2 center, float radius, b2HexColor color);
  void DrawSolidCircle(b2Transform transform, float radius, b2HexColor color);
  void DrawSolidCapsule(b2Vec2 p1, b2Vec2 p2, float radius, b2HexColor color);
  void DrawSegment(b2Vec2 p1, b2Vec2 p2, b2HexColor color);
  void DrawPoint(b2Vec2 p, float size, b2HexColor color);

  sdl_painter::Painter* mPainter{nullptr};  ///< Yalnızca Draw sırasında dolu.
  const Camera* mCamera{nullptr};  ///< Yalnızca Draw sırasında dolu.
  std::vector<sdl_painter::Point>
      mPoints;  ///< Köşe tamponu, yeniden kullanılır.
};

}  // namespace sp_box2d
