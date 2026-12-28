#include "mouse_dragger.h"

#include <optional>

namespace sp_box2d {

namespace {

// Eklemin uygulayabileceği en büyük ivme (m/s^2). Yüksek: tutulan gövde
// imleci sıkı izler, üstündeki yükü de kaldırır; ama sonsuz değil, duvarın
// içinden zorla geçirmez.
constexpr float kMaxAcceleration = 10'000.0F;

}  // namespace

MouseDragger::~MouseDragger() {
  Release();
}

bool MouseDragger::Grab(World& world, b2Vec2 point) {
  Release();
  const std::optional<Body> body = FindDynamicBodyAt(world, point);
  if (!body) {
    return false;
  }
  const b2BodyDef anchor_def = b2DefaultBodyDef();  // Statik, şekilsiz.
  mAnchor = Body{b2CreateBody(world.Id(), &anchor_def)};

  b2MouseJointDef def = b2DefaultMouseJointDef();
  def.bodyIdA = mAnchor.Id();
  def.bodyIdB = body->Id();
  def.target = point;
  def.hertz = 10.0F;
  def.dampingRatio = 0.7F;
  def.maxForce = kMaxAcceleration * b2Body_GetMass(body->Id());
  mJoint = b2CreateMouseJoint(world.Id(), &def);
  b2Joint_WakeBodies(mJoint);
  return true;
}

void MouseDragger::MoveTo(b2Vec2 point) {
  if (!IsActive()) {
    return;
  }
  b2MouseJoint_SetTarget(mJoint, point);
  b2Joint_WakeBodies(mJoint);  // Uyuyan gövde hedefi izlemez.
}

void MouseDragger::Release() noexcept {
  if (IsActive()) {
    b2DestroyJoint(mJoint);
  }
  mJoint = b2_nullJointId;
  mAnchor.Destroy();  // Dünya silindiyse yalnızca tutamağı boşaltır.
}

bool MouseDragger::IsActive() const noexcept {
  return B2_IS_NON_NULL(mJoint) && b2Joint_IsValid(mJoint);
}

}  // namespace sp_box2d
