#include "scene_app.h"

#include <format>
#include <optional>
#include <string>

namespace sp_box2d {

namespace sp = sdl_painter;

SceneApp::SceneApp(const sp::AppConfig& config,
                   std::span<const SceneFactory> scenes)
    : DemoApp(config), mScenes(scenes) {}

bool SceneApp::OnInit() {
  if (!DemoApp::OnInit()) {
    return false;
  }
  LoadScene(0);
  return true;
}

void SceneApp::OnUpdate(float dt) {
  if (!mPaused) {
    mScene->Step(dt);
  }
}

// Ara değer yok: debug draw her zaman son fizik halini çizer. 60 Hz'de sabit
// adım ve vsync ile gözle görülür bir titreme olmaz.
void SceneApp::OnRender(sp::Painter& painter) {
  if (const std::optional<b2Vec2> target = mScene->CameraTarget()) {
    GetCamera().SetCenter(*target);
  }
  BeginFrame(painter);
  mDebugDraw.Draw(mScene->GetWorld(), painter, GetCamera(), mOptions);
  DrawSceneHud(painter);
}

void SceneApp::OnKeyPressed(sp::Key key) {
  if (mScene->OnKey(key)) {
    return;  // Sahne işledi.
  }
  // Rakamlar Key'de bitişik: 1 ilk sahne.
  if (key >= sp::Key::k1 && key <= sp::Key::k9) {
    const auto index =
        static_cast<std::size_t>(key) - static_cast<std::size_t>(sp::Key::k1);
    if (index < mScenes.size()) {
      LoadScene(index);
    }
    return;
  }
  switch (key) {
    case sp::Key::kR:
      LoadScene(mSceneIndex);
      break;
    case sp::Key::kP:
      mPaused = !mPaused;
      break;
    case sp::Key::kB:
      mOptions.bounds = !mOptions.bounds;
      break;
    case sp::Key::kC:
      mOptions.contacts = !mOptions.contacts;
      break;
    default:
      break;
  }
}

void SceneApp::OnKeyReleased(sp::Key key) {
  mScene->OnKeyUp(key);
}

void SceneApp::OnPointerDown(b2Vec2 world) {
  mDragger.Grab(mScene->GetWorld(), world);
}

void SceneApp::OnPointerMove(b2Vec2 world) {
  mDragger.MoveTo(world);
}

void SceneApp::OnPointerUp() {
  mDragger.Release();
}

void SceneApp::LoadScene(std::size_t index) {
  mDragger.Release();  // Eklem eski sahnenin dünyasında.
  mSceneIndex = index;
  // Atamayla eski sahne, dünyası ve bütün gövdeleriyle birlikte silinir.
  mScene = mScenes[index]();
  GetCamera() = mScene->InitialCamera();
}

void SceneApp::DrawSceneHud(sp::Painter& painter) const {
  const b2Counters counters = b2World_GetCounters(mScene->GetWorld().Id());
  DrawHud(painter,
          std::format(
              "{}/{} {}   Gövde: {}   Eklem: {}   Temas: {}   {:.0f} FPS{}\n"
              "{}\n"
              "1-{}: sahne   Sol tuş: sürükle   R: yeniden kur   P: duraklat"
              "   B: AABB ({})   C: temaslar ({})",
              mSceneIndex + 1, mScenes.size(), mScene->Name(),
              counters.bodyCount, counters.jointCount, counters.contactCount,
              Fps(), mPaused ? "   DURAKLATILDI" : "", mScene->Help(),
              mScenes.size(), mOptions.bounds ? "açık" : "kapalı",
              mOptions.contacts ? "açık" : "kapalı"));
}

}  // namespace sp_box2d
