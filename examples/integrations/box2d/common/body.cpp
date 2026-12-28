#include "body.h"

#include <cstddef>

namespace sp_box2d {

namespace {

b2BodyId CreateBodyAt(World& world, b2BodyType type, b2Vec2 position,
                      float angle) {
  b2BodyDef def = b2DefaultBodyDef();
  def.type = type;
  def.position = position;  // Konumu tanımda ver: sonradan taşımak pahalı.
  def.rotation = b2MakeRot(angle);
  return b2CreateBody(world.Id(), &def);
}

b2ShapeDef MakeShapeDef(const Material& material) {
  b2ShapeDef def = b2DefaultShapeDef();
  def.density = material.density;
  def.material.friction = material.friction;
  def.material.restitution = material.restitution;
  return def;
}

b2BodyId CreateStaticBody(World& world) {
  b2BodyDef def = b2DefaultBodyDef();  // Varsayılan tip statik.
  return b2CreateBody(world.Id(), &def);
}

}  // namespace

bool Body::IsValid() const noexcept {
  return B2_IS_NON_NULL(mId) && b2Body_IsValid(mId);
}

b2Vec2 Body::Position() const {
  return b2Body_GetPosition(mId);
}

float Body::Angle() const {
  return b2Rot_GetAngle(b2Body_GetRotation(mId));
}

b2Transform Body::Transform() const {
  return b2Body_GetTransform(mId);
}

void Body::Destroy() {
  if (IsValid()) {
    b2DestroyBody(mId);
  }
  mId = b2_nullBodyId;
}

Body CreateBox(World& world, const BoxSpec& spec) {
  const b2BodyId id = CreateBodyAt(world, spec.type, spec.position, spec.angle);
  const b2ShapeDef shape_def = MakeShapeDef(spec.material);
  const b2Polygon box =
      spec.rounding > 0.0F
          ? b2MakeRoundedBox(spec.half_width, spec.half_height, spec.rounding)
          : b2MakeBox(spec.half_width, spec.half_height);
  b2CreatePolygonShape(id, &shape_def, &box);
  return Body{id};
}

Body CreateCircle(World& world, const CircleSpec& spec) {
  const b2BodyId id = CreateBodyAt(world, spec.type, spec.position, 0.0F);
  const b2ShapeDef shape_def = MakeShapeDef(spec.material);
  const b2Circle circle{b2Vec2{0.0F, 0.0F}, spec.radius};
  b2CreateCircleShape(id, &shape_def, &circle);
  return Body{id};
}

Body CreateCapsule(World& world, const CapsuleSpec& spec) {
  const b2BodyId id = CreateBodyAt(world, spec.type, spec.position, spec.angle);
  const b2ShapeDef shape_def = MakeShapeDef(spec.material);
  const b2Capsule capsule{b2Vec2{-spec.half_length, 0.0F},
                          b2Vec2{spec.half_length, 0.0F}, spec.radius};
  b2CreateCapsuleShape(id, &shape_def, &capsule);
  return Body{id};
}

Body CreatePolygon(World& world, const PolygonSpec& spec) {
  const b2BodyId id = CreateBodyAt(world, spec.type, spec.position, spec.angle);
  const b2ShapeDef shape_def = MakeShapeDef(spec.material);
  b2CreatePolygonShape(id, &shape_def, &spec.polygon);
  return Body{id};
}

Body CreateSegment(World& world, const SegmentSpec& spec) {
  const b2BodyId id = CreateStaticBody(world);
  const b2ShapeDef shape_def = MakeShapeDef(spec.material);
  const b2Segment segment{spec.point1, spec.point2};
  b2CreateSegmentShape(id, &shape_def, &segment);
  return Body{id};
}

Body CreateChain(World& world, const ChainSpec& spec) {
  // Box2D bunu yalnızca assert ile denetler; Release'te hata sessiz kalırdı.
  constexpr std::size_t kMinPoints = 4;
  if (spec.points.size() < kMinPoints) {
    return Body{};
  }
  const b2BodyId id = CreateStaticBody(world);
  b2SurfaceMaterial surface = b2DefaultSurfaceMaterial();
  surface.friction = spec.material.friction;
  surface.restitution = spec.material.restitution;
  b2ChainDef def = b2DefaultChainDef();
  def.points = spec.points.data();
  def.count = static_cast<int>(spec.points.size());
  def.materials = &surface;  // Box2D kopyalar; yerel değişken yeterli.
  def.materialCount = 1;
  def.isLoop = spec.loop;
  b2CreateChain(id, &def);
  return Body{id};
}

std::optional<Body> FindDynamicBodyAt(const World& world, b2Vec2 point) {
  struct Query {
    b2Vec2 point;
    std::optional<Body> found;
  };
  Query query{point, std::nullopt};
  // Önce geniş aşama: noktanın çevresindeki küçük kutuya değen AABB'ler.
  // Sonra şeklin kendisi. Geri çağrı false dönünce sorgu durur.
  const b2Vec2 margin{0.001F, 0.001F};
  const b2AABB box{b2Sub(point, margin), b2Add(point, margin)};
  b2World_OverlapAABB(
      world.Id(), box, b2DefaultQueryFilter(),
      [](b2ShapeId shape, void* context) {
        auto& q = *static_cast<Query*>(context);
        const b2BodyId body = b2Shape_GetBody(shape);
        if (b2Body_GetType(body) != b2_dynamicBody ||
            !b2Shape_TestPoint(shape, q.point)) {
          return true;
        }
        q.found = Body{body};
        return false;
      },
      &query);
  return query.found;
}

void RemoveBodiesBelow(std::vector<Body>& bodies, float height) {
  for (Body& body : bodies) {
    if (body.IsValid() && body.Position().y < height) {
      body.Destroy();  // Tutamağı da null yapar.
    }
  }
  std::erase_if(bodies, [](const Body& body) { return !body.IsValid(); });
}

std::optional<b2Polygon> MakeConvexPolygon(std::span<const b2Vec2> points,
                                           float radius) {
  // b2ComputeHull 8'den fazla noktada da boş zarf döner; std::span'in boyutu
  // size_t, Box2D int istiyor.
  const b2Hull hull =
      b2ComputeHull(points.data(), static_cast<int>(points.size()));
  if (hull.count == 0) {
    return std::nullopt;
  }
  return b2MakePolygon(&hull, radius);
}

}  // namespace sp_box2d
