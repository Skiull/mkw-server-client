#include "SegmentTimer.hh"

#include "game/kart/KartObjectManager.hh"
#include "game/system/GameScene.hh"
#include "game/system/RaceManager.hh"

#include <sp/TimeTrialCheats.hh>
#include <sp/settings/Settings.hh>

namespace SP {

bool SegmentTimer::s_running = false;
bool SegmentTimer::s_hasResult = false;
u32 SegmentTimer::s_frames = 0;
u32 SegmentTimer::s_resultShowFrames = 0;
bool SegmentTimer::s_hasEnd = false;
Vec3 SegmentTimer::s_endPos{};
f32 SegmentTimer::s_endCompletion = 0.0f;

void SegmentTimer::OnSavestateLoad() {
    if (!SegmentTimerAllowed()) {
        return;
    }
    MarkPracticeUsed();
    s_running = true;
    s_hasResult = false;
    s_frames = 0;
    s_resultShowFrames = 0;
}

void SegmentTimer::Stop() {
    if (!s_running) {
        return;
    }
    s_running = false;
    s_hasResult = true;
    s_resultShowFrames = 180; // ~3s at 60fps
}

bool SegmentTimer::CrossingSegmentEnd() {
    if (!s_hasEnd) {
        return false;
    }
    auto *raceManager = System::RaceManager::Instance();
    auto *kartObjectManager = Kart::KartObjectManager::Instance();
    if (!raceManager || !kartObjectManager) {
        return false;
    }
    auto *player = raceManager->player(0);
    auto *object = kartObjectManager->object(0);
    if (!player || !object) {
        return false;
    }

    // Must have reached the end's race% (with a little slack for floating error).
    if (player->raceCompletion() + 0.002f < s_endCompletion) {
        return false;
    }

    const Vec3 *pos = object->getPos();
    f32 dx = pos->x - s_endPos.x;
    f32 dy = pos->y - s_endPos.y;
    f32 dz = pos->z - s_endPos.z;
    f32 distSq = dx * dx + dy * dy + dz * dz;
    // ~750 units — wide enough for a line cross, tight enough to avoid early stops.
    return distSq < (750.0f * 750.0f);
}

void SegmentTimer::Calc() {
    if (!SegmentTimerAllowed()) {
        s_running = false;
        return;
    }

    // RacePage keeps calculating under the pause menu, but the race itself stands still (the game
    // skips calcSubsystems while paused). Hold the elapsed time, and the result flash, with it.
    if (System::GameScene::IsPaused()) {
        return;
    }

    if (s_running) {
        s_frames++;
        auto *raceManager = System::RaceManager::Instance();
        if (raceManager && raceManager->player(0)->hasFinished()) {
            Stop();
        } else if (CrossingSegmentEnd()) {
            Stop();
        }
    }

    if (s_resultShowFrames > 0) {
        s_resultShowFrames--;
    }
}

void SegmentTimer::SetSegmentEndFromPlayer() {
    if (!SegmentTimerAllowed()) {
        return;
    }
    auto *raceManager = System::RaceManager::Instance();
    auto *kartObjectManager = Kart::KartObjectManager::Instance();
    if (!raceManager || !kartObjectManager) {
        return;
    }
    auto *player = raceManager->player(0);
    auto *object = kartObjectManager->object(0);
    if (!player || !object) {
        return;
    }
    MarkPracticeUsed();
    s_endPos = *object->getPos();
    s_endCompletion = player->raceCompletion();
    s_hasEnd = true;
}

void SegmentTimer::ClearSegmentEnd() {
    s_hasEnd = false;
}

bool SegmentTimer::HasSegmentEnd() {
    return s_hasEnd;
}

bool SegmentTimer::IsRunning() {
    return s_running;
}

bool SegmentTimer::HasResult() {
    return s_hasResult;
}

bool SegmentTimer::ShouldFlashResult() {
    return s_hasResult && s_resultShowFrames > 0;
}

u32 SegmentTimer::ElapsedFrames() {
    return s_frames;
}

void SegmentTimer::FormatTime(u32 frames, u32 &outMin, u32 &outSec, u32 &outMs) {
    // MKW race timing is 60fps; match typical TT display (mm:ss.mmm).
    u32 totalMs = (frames * 1000u) / 60u;
    outMin = totalMs / 60000u;
    outSec = (totalMs / 1000u) % 60u;
    outMs = totalMs % 1000u;
}

} // namespace SP
