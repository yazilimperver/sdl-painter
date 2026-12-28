#include "debug_draw.h"

#include <sdl_painter/brush.h>
#include <sdl_painter/pen.h>

#include <cstddef>

namespace sp_box2d {

namespace sp = sdl_painter;

void ToScreen(std::span<const b2Vec2> local_vertices, b2Transform transform,
              const Camera& camera, std::vector<sp::Point>& out) {
  out.clear();
  for (const b2Vec2& vertex : local_vertices) {
    out.push_back(camera.WorldToScreen(b2TransformPoint(transform, vertex)));
  }
}

void DebugDraw::Draw(const World& world, sp::Painter& painter,
                     const Camera& camera, const DebugDrawOptions& options) {
  mPainter = &painter;
  mCamera = &camera;

  // Varsayılan tanım bütün işaretçileri boş fonksiyonlarla doldurur;
  // yalnızca kullandıklarımızı değiştiririz. Yakalamasız bir lambda C fonksiyon
  // işaretçisine dönüşür. Box2D her çağrıda context'i geri verir; oradan
  // nesneye ve üye fonksiyona geçilir. (işaretçi, adet) çifti de std::span
  // olur.
  b2DebugDraw draw = b2DefaultDebugDraw();
  draw.DrawPolygonFcn = [](const b2Vec2* vertices, int count, b2HexColor color,
                           void* context) {
    static_cast<DebugDraw*>(context)->DrawPolygon(
        {vertices, static_cast<std::size_t>(count)}, color);
  };
  draw.DrawSolidPolygonFcn = [](b2Transform transform, const b2Vec2* vertices,
                                int count, float radius, b2HexColor color,
                                void* context) {
    static_cast<DebugDraw*>(context)->DrawSolidPolygon(
        transform, {vertices, static_cast<std::size_t>(count)}, radius, color);
  };
  draw.DrawCircleFcn = [](b2Vec2 center, float radius, b2HexColor color,
                          void* context) {
    static_cast<DebugDraw*>(context)->DrawCircle(center, radius, color);
  };
  draw.DrawSolidCircleFcn = [](b2Transform transform, float radius,
                               b2HexColor color, void* context) {
    static_cast<DebugDraw*>(context)->DrawSolidCircle(transform, radius, color);
  };
  draw.DrawSolidCapsuleFcn = [](b2Vec2 p1, b2Vec2 p2, float radius,
                                b2HexColor color, void* context) {
    static_cast<DebugDraw*>(context)->DrawSolidCapsule(p1, p2, radius, color);
  };
  draw.DrawSegmentFcn = [](b2Vec2 p1, b2Vec2 p2, b2HexColor color,
                           void* context) {
    static_cast<DebugDraw*>(context)->DrawSegment(p1, p2, color);
  };
  draw.DrawPointFcn = [](b2Vec2 p, float size, b2HexColor color,
                         void* context) {
    static_cast<DebugDraw*>(context)->DrawPoint(p, size, color);
  };
  draw.drawShapes = options.shapes;
  draw.drawJoints = options.joints;
  draw.drawBounds = options.bounds;
  draw.drawContacts = options.contacts;
  draw.drawContactNormals = options.contacts;
  draw.context = this;

  b2World_Draw(world.Id(), &draw);

  // Painter ve kamera yalnızca bu çağrı boyunca ödünç alındı.
  mPainter = nullptr;
  mCamera = nullptr;
}

// Dünya koordinatında kapalı çokgen; AABB'ler böyle gelir.
void DebugDraw::DrawPolygon(std::span<const b2Vec2> vertices,
                            b2HexColor color) {
  ToScreen(vertices, b2Transform_identity, *mCamera, mPoints);
  mPainter->SetPen(sp::Pen(ToColor(color), 1.0F));
  mPainter->DrawPolygon(mPoints);
}

// Köşeler gövdeye göre yerel; dönüşüm ayrıca gelir.
void DebugDraw::DrawSolidPolygon(b2Transform transform,
                                 std::span<const b2Vec2> vertices, float radius,
                                 b2HexColor color) {
  ToScreen(vertices, transform, *mCamera, mPoints);
  const sp::Color fill = FillColor(color);
  const sp::Color edge = ToColor(color);
  if (radius > 0.0F) {
    // D-13: yuvarlatılmış poligon, çekirdeğin her yöne radius kadar
    // şişirilmiş hali. Çekirdeği 2 x radius kalınlığında, yuvarlak
    // birleşimli bir kalemle çizince kalemin dış kenarı tam o biçim olur;
    // köşelerdeki yuvarlak birleşim de yuvarlatılmış köşeleri verir. Kalemin
    // dış konturu (her yana 1 piksel) kenar çizgisi olur. Ardından çekirdek
    // doldurulur ve konturun içe taşan kısmını kapatır.
    sp::Pen pen(fill, 2.0F * mCamera->ToPixels(radius), edge, 1.0F);
    pen.SetJoinStyle(sp::LineJoin::kRound);
    mPainter->SetPen(pen);
    mPainter->DrawPolygon(mPoints);
    mPainter->SetBrush(sp::Brush(fill));
    mPainter->FillPolygon(mPoints);
    return;
  }
  mPainter->SetBrush(sp::Brush(fill));
  mPainter->FillPolygon(mPoints);
  mPainter->SetPen(sp::Pen(edge, 1.0F));
  mPainter->DrawPolygon(mPoints);
}

// İçi boş daire; menteşelerin yeri böyle gelir.
void DebugDraw::DrawCircle(b2Vec2 center, float radius, b2HexColor color) {
  mPainter->SetPen(sp::Pen(ToColor(color), 1.0F));
  mPainter->DrawCircle(mCamera->WorldToScreen(center),
                       mCamera->ToPixels(radius));
}

void DebugDraw::DrawSolidCircle(b2Transform transform, float radius,
                                b2HexColor color) {
  const sp::Point center = mCamera->WorldToScreen(transform.p);
  const float pixels = mCamera->ToPixels(radius);
  mPainter->SetBrush(sp::Brush(FillColor(color)));
  mPainter->FillCircle(center, pixels);
  mPainter->SetPen(sp::Pen(ToColor(color), 1.0F));
  mPainter->DrawCircle(center, pixels);
  // Dönüş görünsün diye yerel x ekseni boyunca bir yarıçap.
  const sp::Point rim =
      mCamera->WorldToScreen(b2TransformPoint(transform, {radius, 0.0F}));
  mPainter->DrawLine(center, rim);
}

// Kapsül: iki merkez arasındaki doğru parçasının radius kadar şişirilmiş
// hali. Yuvarlak uçlu, 2 x radius kalınlığında tek bir çizgi.
void DebugDraw::DrawSolidCapsule(b2Vec2 p1, b2Vec2 p2, float radius,
                                 b2HexColor color) {
  const sp::Point a = mCamera->WorldToScreen(p1);
  const sp::Point b = mCamera->WorldToScreen(p2);
  const sp::Color edge = ToColor(color);
  sp::Pen pen(FillColor(color), 2.0F * mCamera->ToPixels(radius), edge, 1.0F);
  pen.SetCapStyle(sp::LineCap::kRound);
  mPainter->SetPen(pen);
  mPainter->DrawLine(a, b);
  mPainter->SetPen(sp::Pen(edge, 1.0F));
  mPainter->DrawLine(a, b);  // Eksen: dönüş görünsün.
}

void DebugDraw::DrawSegment(b2Vec2 p1, b2Vec2 p2, b2HexColor color) {
  mPainter->SetPen(sp::Pen(ToColor(color), 1.0F));
  mPainter->DrawLine(mCamera->WorldToScreen(p1), mCamera->WorldToScreen(p2));
}

// size piksel cinsinden (Box2D'nin örnek uygulaması da öyle yorumlar).
void DebugDraw::DrawPoint(b2Vec2 p, float size, b2HexColor color) {
  mPainter->SetBrush(sp::Brush(ToColor(color)));
  mPainter->FillCircle(mCamera->WorldToScreen(p), 0.5F * size);
}

}  // namespace sp_box2d
