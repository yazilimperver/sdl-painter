#include "joint.h"

namespace sp_box2d {

b2JointId CreateHinge(World& world, const HingeSpec& spec) {
  b2RevoluteJointDef def = b2DefaultRevoluteJointDef();
  def.bodyIdA = spec.body_a.Id();
  def.bodyIdB = spec.body_b.Id();
  // Çapalar gövdelere göre yerel; tarif tek bir dünya noktası ister.
  def.localAnchorA = b2Body_GetLocalPoint(def.bodyIdA, spec.pivot);
  def.localAnchorB = b2Body_GetLocalPoint(def.bodyIdB, spec.pivot);
  // Hedef hızı 0 olan motor, azami torkuna kadar dönmeye direnir: sürtünme.
  def.enableMotor = spec.friction_torque > 0.0F;
  def.maxMotorTorque = spec.friction_torque;
  return b2CreateRevoluteJoint(world.Id(), &def);
}

b2JointId CreateWheel(World& world, const WheelSpec& spec) {
  b2WheelJointDef def = b2DefaultWheelJointDef();
  def.bodyIdA = spec.chassis.Id();
  def.bodyIdB = spec.wheel.Id();
  def.localAnchorA = b2Body_GetLocalPoint(def.bodyIdA, spec.wheel.Position());
  def.localAxisA = spec.axis;
  def.enableSpring = true;
  def.hertz = spec.hertz;
  def.dampingRatio = spec.damping_ratio;
  def.enableLimit = true;
  def.lowerTranslation = -spec.travel;
  def.upperTranslation = spec.travel;
  def.enableMotor = spec.max_motor_torque > 0.0F;
  def.maxMotorTorque = spec.max_motor_torque;
  return b2CreateWheelJoint(world.Id(), &def);
}

}  // namespace sp_box2d
