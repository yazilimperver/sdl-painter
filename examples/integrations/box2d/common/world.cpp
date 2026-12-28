#include "world.h"

#include <utility>

namespace sp_box2d {

World::World(const WorldSettings& settings)
    : mSubStepCount(settings.sub_step_count) {
  b2WorldDef def = b2DefaultWorldDef();
  def.gravity = settings.gravity;
  mId = b2CreateWorld(&def);
}

World::~World() {
  Destroy();
}

World::World(World&& other) noexcept
    : mId(std::exchange(other.mId, b2_nullWorldId)),
      mSubStepCount(other.mSubStepCount) {}

World& World::operator=(World&& other) noexcept {
  if (this != &other) {
    Destroy();
    mId = std::exchange(other.mId, b2_nullWorldId);
    mSubStepCount = other.mSubStepCount;
  }
  return *this;
}

void World::Step(float time_step) {
  b2World_Step(mId, time_step, mSubStepCount);
}

bool World::IsValid() const noexcept {
  return B2_IS_NON_NULL(mId) && b2World_IsValid(mId);
}

void World::Destroy() noexcept {
  if (B2_IS_NON_NULL(mId)) {
    b2DestroyWorld(mId);
    mId = b2_nullWorldId;
  }
}

}  // namespace sp_box2d
