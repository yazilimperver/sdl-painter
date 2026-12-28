#pragma once

#include <optional>
#include <string>

namespace sp_box2d {

/// @brief Sistemde bilinen yerlerde aranan ilk TTF fontunun yolu.
///
/// SDLPainter font gömmez; hangi fontun kullanılacağı uygulamanın kararıdır.
/// Örnekler repoya font koymamak için sistemdekini kullanır.
/// @return Bulunan dosyanın yolu; hiçbiri yoksa `std::nullopt`.
[[nodiscard]] std::optional<std::string> FindSystemFont();

}  // namespace sp_box2d
