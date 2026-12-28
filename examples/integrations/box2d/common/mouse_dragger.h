#pragma once

#include <box2d/box2d.h>

#include "body.h"
#include "world.h"

namespace sp_box2d {

/// @brief Bir gövdeyi fareyle sürükler: Box2D fare ekleminin sahibi (RAII).
///
/// Tutma sırasında dünyada iki geçici nesne yaşar: şekilsiz statik bir
/// yardımcı gövde ve fare eklemi. İkisi de @ref Release ile ya da yıkıcıda
/// silinir. Sürüklenen gövde ya da dünya daha önce silinirse kimlikler
/// geçersizleşir; bütün fonksiyonlar bunu denetler.
class MouseDragger {
 public:
  MouseDragger() = default;
  ~MouseDragger();

  MouseDragger(const MouseDragger&) = delete;
  MouseDragger& operator=(const MouseDragger&) = delete;
  MouseDragger(MouseDragger&&) = delete;
  MouseDragger& operator=(MouseDragger&&) = delete;

  /// @brief @p point altındaki dinamik gövdeyi tutar; önceki tutuş bırakılır.
  /// @return O noktada dinamik gövde yoksa false.
  bool Grab(World& world, b2Vec2 point);

  /// @brief Tutulan noktanın hedefini taşır; tutuş yoksa bir şey yapmaz.
  void MoveTo(b2Vec2 point);

  /// @brief Gövdeyi bırakır; tutuş yoksa bir şey yapmaz.
  void Release() noexcept;

  /// @brief Hala bir gövde tutuluyor mu?
  [[nodiscard]] bool IsActive() const noexcept;

 private:
  b2JointId mJoint{};
  Body mAnchor;
};

}  // namespace sp_box2d
