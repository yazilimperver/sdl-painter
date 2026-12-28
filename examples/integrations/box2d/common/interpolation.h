#pragma once

#include <box2d/math_functions.h>

namespace sp_box2d {

/// @brief İki fizik hali arasında ara değer.
///
/// Konum doğrusal (`b2Lerp`), dönüş normalleştirilmiş doğrusal (`b2NLerp`)
/// ara değerle bulunur. Dönüş açı olarak değil, (cos, sin) çifti olarak
/// karıştırıldığı için -pi/pi sınırında kısa yoldan gider.
/// @param previous Bir önceki adımdaki hal.
/// @param current Son adımdaki hal.
/// @param alpha 0 önceki hal, 1 son hal; arası ikisinin karışımı.
[[nodiscard]] inline b2Transform Interpolate(b2Transform previous,
                                             b2Transform current,
                                             float alpha) noexcept {
  return {b2Lerp(previous.p, current.p, alpha),
          b2NLerp(previous.q, current.q, alpha)};
}

}  // namespace sp_box2d
