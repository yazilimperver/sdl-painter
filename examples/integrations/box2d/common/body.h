#pragma once

#include <box2d/box2d.h>
#include <optional>
#include <span>
#include <vector>

#include "world.h"

namespace sp_box2d {

/// @brief Bir Box2D gövdesine sahiplenmeyen tutamak.
///
/// Gövdenin sahibi dünyadır: dünya yok edilince gövde de yok olur. Tutamak
/// bu yüzden yıkıcısında hiçbir şey silmez; yalnızca kimliği taşır ve sık
/// kullanılan sorguları sarar. Kimlik eskiyse (gövde ya da dünya silinmişse)
/// @ref IsValid false döner; diğer üyeler geçerli bir gövde varsayar.
class Body {
 public:
  /// @brief Boş (null) tutamak.
  constexpr Body() noexcept = default;

  /// @brief Var olan bir gövde kimliğini sarar.
  constexpr explicit Body(b2BodyId id) noexcept : mId(id) {}

  /// @brief Box2D kimliği: C API'sine doğrudan geçmek için.
  [[nodiscard]] constexpr b2BodyId Id() const noexcept { return mId; }

  /// @brief Gövde hala yaşıyor mu?
  [[nodiscard]] bool IsValid() const noexcept;

  /// @brief Gövde orijininin dünya konumu (metre).
  [[nodiscard]] b2Vec2 Position() const;

  /// @brief Gövdenin açısı (radyan, [-pi, pi]).
  [[nodiscard]] float Angle() const;

  /// @brief Konum ve dönüş birlikte.
  [[nodiscard]] b2Transform Transform() const;

  /// @brief Gövde geçerliyse siler (şekilleri ve eklemleriyle); tutamağı
  ///        null yapar.
  void Destroy();

  /// @brief Aynı gövdeyi mi gösteriyorlar? C++20'de `!=` bundan türetilir.
  friend bool operator==(Body a, Body b) noexcept {
    return B2_ID_EQUALS(a.mId, b.mId);
  }

 private:
  b2BodyId mId{};
};

/// @brief Şekil malzemesi.
struct Material {
  float density{1.0F};      ///< kg/m^2
  float friction{0.6F};     ///< Box2D varsayılanı 0.6
  float restitution{0.0F};  ///< sekme; 0 sekmez
};

/// @brief Tek kutu şekilli gövde tarifi.
///
/// Designated initializer ile yalnızca değişen alanlar yazılır; alanlar
/// bildirim sırasıyla verilmelidir:
/// `CreateBox(world, {.position = {0.0F, 4.0F}, .half_width = 1.0F})`
struct BoxSpec {
  b2Vec2 position{0.0F, 0.0F};  ///< metre
  float angle{0.0F};            ///< radyan
  float half_width{0.5F};       ///< metre (yarı genişlik)
  float half_height{0.5F};      ///< metre (yarı yükseklik)
  /// Köşe yuvarlatma yarıçapı (metre); 0 keskin köşe. Yuvarlatma kutuyu her
  /// yöne bu kadar büyütür.
  float rounding{0.0F};
  b2BodyType type{b2_dynamicBody};
  Material material{};
};

/// @brief Tek daire şekilli gövde tarifi.
struct CircleSpec {
  b2Vec2 position{0.0F, 0.0F};  ///< metre
  float radius{0.5F};           ///< metre
  b2BodyType type{b2_dynamicBody};
  Material material{};
};

/// @brief Tek kapsül şekilli gövde tarifi: iki yarım daire ve aradaki
///        dikdörtgen. Merkezler gövdenin yerel x ekseni üzerinde.
struct CapsuleSpec {
  b2Vec2 position{0.0F, 0.0F};  ///< metre
  float angle{0.0F};            ///< radyan
  float half_length{0.5F};  ///< İki merkez arası uzaklığın yarısı (metre).
  float radius{0.25F};      ///< metre
  b2BodyType type{b2_dynamicBody};
  Material material{};
};

/// @brief Tek dışbükey poligon şekilli gövde tarifi.
struct PolygonSpec {
  b2Vec2 position{0.0F, 0.0F};  ///< metre
  float angle{0.0F};            ///< radyan
  /// Gövdeye göre yerel poligon; @ref MakeConvexPolygon ya da Box2D'nin
  /// `b2Make*` fonksiyonlarından gelmeli.
  b2Polygon polygon{};
  b2BodyType type{b2_dynamicBody};
  Material material{};
};

/// @brief Statik tek doğru parçası tarifi (dünya koordinatında).
struct SegmentSpec {
  b2Vec2 point1{0.0F, 0.0F};  ///< metre
  b2Vec2 point2{1.0F, 0.0F};  ///< metre
  Material material{};
};

/// @brief Statik zincir tarifi: arka arkaya bağlı, tek yüzlü doğru parçaları.
///
/// Kapalı zincirde noktalar saat yönünün tersine sıralanırsa çarpışma
/// yüzü dışarı bakar: arazinin üstündeki gövdeler üstte kalır.
struct ChainSpec {
  std::span<const b2Vec2> points{};  ///< En az 4 nokta; Box2D kopyalar.
  bool loop{true};                   ///< Son noktayı ilkine bağla.
  Material material{};               ///< density kullanılmaz.
};

/// @brief Tarife göre kutu gövdesi oluşturur.
///
/// Dönüş değeri [[nodiscard]] değil: zemin gibi bir daha dokunulmayacak
/// gövdelerin tutamağını atmak olağan.
Body CreateBox(World& world, const BoxSpec& spec);

/// @brief Tarife göre daire gövdesi oluşturur.
Body CreateCircle(World& world, const CircleSpec& spec);

/// @brief Tarife göre kapsül gövdesi oluşturur.
Body CreateCapsule(World& world, const CapsuleSpec& spec);

/// @brief Tarife göre poligon gövdesi oluşturur.
Body CreatePolygon(World& world, const PolygonSpec& spec);

/// @brief Statik bir gövdeye tek doğru parçası ekler.
Body CreateSegment(World& world, const SegmentSpec& spec);

/// @brief Statik bir gövdeye zincir ekler.
/// @return 4'ten az nokta verilirse boş tutamak; gövde oluşturulmaz.
Body CreateChain(World& world, const ChainSpec& spec);

/// @brief @p point'i içeren bir dinamik gövde bulur (şeklin kendisiyle sınanır,
///        AABB'siyle değil).
[[nodiscard]] std::optional<Body> FindDynamicBodyAt(const World& world,
                                                    b2Vec2 point);

/// @brief @p height yüksekliğinin altına düşen gövdeleri dünyadan ve listeden
///        siler. Başka yerde silinmiş gövdelerin tutamakları da çıkarılır.
void RemoveBodiesBelow(std::vector<Body>& bodies, float height);

/// @brief Noktaların dışbükey zarfından poligon kurar.
///
/// Box2D poligonları dışbükeydir ve en fazla 8 köşelidir. İçbükey bir
/// nokta kümesi verilirse zarfı (içteki noktalar atılmış hali) döner.
/// @param radius Köşe yuvarlatma yarıçapı (metre).
/// @return Zarf kurulamazsa (3'ten az ya da 8'den fazla nokta, hepsi aynı
///         doğru üzerinde, hepsi neredeyse aynı yerde) `std::nullopt`.
[[nodiscard]] std::optional<b2Polygon> MakeConvexPolygon(
    std::span<const b2Vec2> points, float radius = 0.0F);

}  // namespace sp_box2d
