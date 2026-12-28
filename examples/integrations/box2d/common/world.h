#pragma once

#include <box2d/box2d.h>
#include <cstdint>

namespace sp_box2d {

/// @brief Dünya kurulum ayarları.
///
/// Sınıfın dışında tanımlı: iç içe bir yapı varsayılan üye ilklendiricileriyle
/// aynı sınıfın kurucusunda `= {}` varsayılan argümanı olarak kullanılamaz
/// (GCC ve Clang "default member initializer ... needed" hatası verir).
struct WorldSettings {
  b2Vec2 gravity{0.0F, -10.0F};  ///< m/s^2; +y yukarı.
  int32_t sub_step_count{4};     ///< Alt adım sayısı; Box2D'nin önerisi 4.
};

/// @brief Bir Box2D dünyasının tek sahibi (RAII).
///
/// Taşınabilir, kopyalanamaz. Yıkıcı dünyayı ve içindeki bütün gövde, şekil
/// ve eklemleri yok eder. Taşınan nesne boş kalır (@ref IsValid false).
class World {
 public:
  /// @brief Dünyayı verilen ayarlarla oluşturur.
  explicit World(const WorldSettings& settings = {});

  /// @brief Dünyayı (geçerliyse) yok eder.
  ~World();

  World(const World&) = delete;
  World& operator=(const World&) = delete;

  /// @brief Sahipliği devralır; @p other boş kalır.
  World(World&& other) noexcept;

  /// @brief Kendi dünyasını yok eder, sonra @p other'ınkini devralır.
  World& operator=(World&& other) noexcept;

  /// @brief Simülasyonu bir adım ilerletir.
  /// @param time_step Adım süresi (saniye); sabit tutulmalı.
  /// @pre IsValid()
  void Step(float time_step);

  /// @brief Box2D kimliği: C API'sine doğrudan geçmek için.
  [[nodiscard]] b2WorldId Id() const noexcept { return mId; }

  /// @brief Dünya yaşıyor mu? Taşındıktan sonra false.
  [[nodiscard]] bool IsValid() const noexcept;

 private:
  /// @brief Dünyayı yok eder ve kimliği null yapar; boşsa bir şey yapmaz.
  void Destroy() noexcept;

  b2WorldId mId{};  ///< Sıfırla ilklenen kimlik null'dır.
  int32_t mSubStepCount{4};
};

}  // namespace sp_box2d
