#include "system_font.h"

#include <array>
#include <filesystem>
#include <string_view>
#include <system_error>

namespace sp_box2d {

namespace {

using namespace std::string_view_literals;

constexpr std::array kFontCandidates{
#ifdef _WIN32
    "C:/Windows/Fonts/segoeui.ttf"sv,
    "C:/Windows/Fonts/arial.ttf"sv,
#elif defined(__APPLE__)
    "/System/Library/Fonts/Supplemental/Arial.ttf"sv,
    "/Library/Fonts/Arial.ttf"sv,
#else
    "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"sv,
    "/usr/share/fonts/TTF/DejaVuSans.ttf"sv,
    "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf"sv,
#endif
};

}  // namespace

std::optional<std::string> FindSystemFont() {
  for (const std::string_view candidate : kFontCandidates) {
    // error_code alan aşırı yükleme istisna atmaz; erişilemeyen yol "yok"
    // sayılır.
    std::error_code error;
    if (std::filesystem::exists(std::filesystem::path(candidate), error)) {
      return std::string(candidate);
    }
  }
  return std::nullopt;
}

}  // namespace sp_box2d
