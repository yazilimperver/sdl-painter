#pragma once

#include <sdl_painter/app/events.h>

#include <memory>
#include <optional>
#include <string_view>

#include "camera.h"
#include "world.h"

namespace sp_box2d {

/// @brief Bir örnekte seçilebilen sahne: kendi dünyasının sahibi.
///
/// Türeyen sınıfın kurucusu gövdeleri kurar; kurulan sahne çalışmaya hazırdır.
/// Sahne silinince dünyası da (bütün gövdeleriyle) silinir, bu yüzden
/// sahnenin sakladığı tutamaklar sahne yaşadıkça geçerlidir.
///
/// Çok biçimli taban sınıf: kopyalanamaz ve taşınamaz (dilimlenmeyi önler);
/// `std::unique_ptr<Scene>` ile tutulur.
class Scene {
 public:
  explicit Scene(const WorldSettings& settings = {}) : mWorld(settings) {}
  virtual ~Scene() = default;

  Scene(const Scene&) = delete;
  Scene& operator=(const Scene&) = delete;
  Scene(Scene&&) = delete;
  Scene& operator=(Scene&&) = delete;

  /// @brief HUD'da görünen ad.
  [[nodiscard]] virtual std::string_view Name() const = 0;

  /// @brief Sahneye özgü tuşların tek satırlık açıklaması.
  [[nodiscard]] virtual std::string_view Help() const { return {}; }

  /// @brief Sahne açılırken kullanılacak kamera.
  [[nodiscard]] virtual Camera InitialCamera() const {
    return Camera{{0.0F, 5.0F}, 50.0F, 1280.0F, 720.0F};
  }

  /// @brief Sahneye özgü tuş.
  /// @return Tuşu işlediyse true; uygulama o zaman kendisi işlemez.
  virtual bool OnKey(sdl_painter::Key key) {
    (void)key;
    return false;
  }

  /// @brief Tuş bırakıldı. Basılı tutma takip eden sahneler için.
  virtual void OnKeyUp(sdl_painter::Key key) { (void)key; }

  /// @brief Kameranın izleyeceği nokta; boşsa kamera serbest.
  [[nodiscard]] virtual std::optional<b2Vec2> CameraTarget() const {
    return std::nullopt;
  }

  /// @brief Simülasyonu bir adım ilerletir: önce @ref Update, sonra dünya.
  ///
  /// Sanal değil (NVI deseni): sıra tek yerde sabit, türeyen sınıf yalnızca
  /// kendi işini @ref Update'te yapar.
  void Step(float time_step) {
    Update(time_step);
    mWorld.Step(time_step);
  }

  /// @brief Sahnenin dünyası.
  [[nodiscard]] World& GetWorld() noexcept { return mWorld; }
  [[nodiscard]] const World& GetWorld() const noexcept { return mWorld; }

 protected:
  /// @brief Her fizik adımından önce çağrılır (ör. gövde eklemek için).
  virtual void Update(float time_step) { (void)time_step; }

 private:
  World mWorld;
};

/// @brief Yeni bir sahne kuran fonksiyon. Örnek, sahne listesini bunların
///        dizisi olarak tutar.
using SceneFactory = std::unique_ptr<Scene> (*)();

/// @brief `T` sahnesini kuran fabrika; `SceneFactory`'ye dönüşür.
template <typename T>
std::unique_ptr<Scene> MakeScene() {
  return std::make_unique<T>();
}

}  // namespace sp_box2d
