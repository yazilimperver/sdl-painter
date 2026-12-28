#pragma once

#include <box2d/box2d.h>

#include "body.h"
#include "world.h"

namespace sp_box2d {

/// @brief Menteşe tarifi: iki gövde ortak bir noktanın çevresinde döner.
struct HingeSpec {
  Body body_a{};
  Body body_b{};
  b2Vec2 pivot{0.0F, 0.0F};  ///< Dünya koordinatında (metre).
  /// 0'dan büyükse bağıl dönmeye bu torka (N m) kadar direnen sürtünme.
  float friction_torque{0.0F};
};

/// @brief Tekerlek tarifi: süspansiyon ekseni boyunca yaylanan, serbest dönen
///        ve motorla sürülebilen tekerlek. Mil, tekerleğin merkezinde.
struct WheelSpec {
  Body chassis{};
  Body wheel{};
  b2Vec2 axis{0.0F, 1.0F};  ///< Süspansiyon ekseni, şasiye göre yerel birim.
  float hertz{5.0F};        ///< Yay sertliği.
  float damping_ratio{0.7F};
  float travel{0.25F};           ///< Eksen boyunca her yöne en çok kayma (m).
  float max_motor_torque{0.0F};  ///< N m; 0 ise motor kapalı.
};

/// @brief Menteşe oluşturur. Bağlı iki gövde birbiriyle çarpışmaz.
///
/// Eklemin sahibi dünyadır; gövdelerden biri silinince eklem de silinir.
b2JointId CreateHinge(World& world, const HingeSpec& spec);

/// @brief Tekerlek eklemi oluşturur. Bağlı iki gövde birbiriyle çarpışmaz.
b2JointId CreateWheel(World& world, const WheelSpec& spec);

}  // namespace sp_box2d
